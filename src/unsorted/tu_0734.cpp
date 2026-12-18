// TU 734, 0x0736ea0..0x07386e7, 14 functions.
// No source path string. Module inferred from neighbouring camera TUs.
#include "unk/camera-recon.h"
using namespace Unk_Cam;
#include "unk/anim-layer.h"
#include "unk/msg.h"

using Source=Unk_CameraAnimSource;
using List=Unk_CameraAnimSourceList;
using Compare=I32(*)(const Source*,const Source*);
void* operator new[](size_t);
struct Unk_AnimRef598 {
    Process* object;
    const Unk_AnimStateLayer* layer;
    Unk_AnimStateInstance* instance;
};
struct SimpleRef {
    Process* object;
    const Unk_AnimSimpleLayer* layer;
    const Unk_AnimSimpleInstance* instance;
};
Unk_AnimRef598 sub_06022d0(Unk_ProcessHandle*);
const AnimLayer* sub_09fab70(const void*,U32);
const Unk_AnimSimpleInstance* sub_09e1360(const Unk_AnimSimpleLayer*,U32);
SimpleRef sub_0737ad0(const Source*);
I32 sub_0737530(const Source*,const Source*);
void sub_0737bb0(Source*,I32,Compare,I32*,U32);
static Unk_AnimRef598 state(const Source* s) { return sub_06022d0((Unk_ProcessHandle*)s); }
static void copySource(Source& a,const Source& b)
{
    a.m_pRec=b.m_pRec;
    a.m_pid=b.m_pid;
    a.m_layerId=b.m_layerId;
    a.m_instanceId=b.m_instanceId;
    a.field_18=b.field_18;
    a.field_20=b.field_20;
    a.field_1c=b.field_1c;
    a.field_28=b.field_28;
    a.field_2c=b.field_2c;
}

// @func 0x00736ea0
Unk_CameraAnimParams sub_0736ea0(const Source* src,U32 key)
{
    Unk_CameraAnimParams params;
    auto* a=state(src).instance;
    auto* b=sub_0737ad0(src).instance;
    if (a || b) {
        Unk_CameraAnimIterator it;
        it.m_frame=at<BoundFrame>(Unk_ProcessFromHandle(src->m_pRec,src->m_pid),0xd0);
        at<void*>(&it,0x68)=a;
        at<const void*>(&it,0x70)=b;
        it.m_index=key;
        it.sub_0740520(&params);
    }
    return params;
}

// @func 0x00736ff0
void sub_0736ff0(List*) {}

// @func 0x00737000
void Unk_CameraAnimSourceList::sub_0737000(const Source* p)
{
    if (m_numAnimations<16) copySource(m_sources[m_numAnimations++],*p);
    else if (!field_304) {
        sub_0bedd70("WARNING: Too many objects are sending camera animations each frame.\n");
        field_304=true;
    }
}

static bool contains(const List& list,const Source& s)
{
    for (int i=0;i<list.m_numAnimations;i++) {
        const auto& a=list.m_sources[i];
        if (a.m_pRec==s.m_pRec && a.m_pid==s.m_pid &&
            a.m_layerId==s.m_layerId && a.field_1c==s.field_1c &&
            a.m_instanceId==s.m_instanceId && a.field_18==s.field_18 &&
            a.field_28==s.field_28 && a.field_2c==s.field_2c) return true;
    }
    return false;
}

// 0x7370a0 returns the match in AL. The existing declaration omits this
// result, so use the same test directly for the value-consuming callers.
// @func 0x007370a0
void Unk_CameraAnimSourceList::sub_07370a0(const Source* p)
{
    (void)contains(*this,*p);
}

static bool live(const Source& s) { return sub_0737ad0(&s).instance || state(&s).instance; }
static bool subset(const List& a,const List& b)
{
    for (int i=0;i<a.m_numAnimations;i++)
        if (live(a.m_sources[i]) && !contains(b,a.m_sources[i])) return false;
    return true;
}

// @func 0x00737140
bool Unk_CameraAnimSourceList::sub_0737140(const List* other) const
{
    return subset(*this,*other) && subset(*other,*this);
}

// @func 0x007373b0
void sub_07373b0(List* l)
{
    for (int i=l->m_numAnimations-1;i>=0;i--)
        if (!live(l->m_sources[i]))
            copySource(l->m_sources[i],l->m_sources[--l->m_numAnimations]);
    l->field_304=false;
}

// @func 0x007374b0
void sub_07374b0(List* l)
{
    U64 n=U32(l->m_numAnimations);   // zero-extended count [V mov ebx; cmp rbx,2]
    if (n<2) return;
    ScopedTempAllocator temp("",0,"");
    U64 size=n*sizeof(Source);
    sub_0737bb0(l->m_sources,n,sub_0737530,(I32*)operator new[](size),size);
}

static bool current(const Source* p)
{
    if (!p->field_20) return false;
    if (p->field_1c==1) {
        auto ref=state(p);
        return ref.instance && ref.instance==sub_09fbd30(ref.layer);
    }
    if (p->field_1c==2) {
        auto ref=sub_0737ad0(p);
        return ref.instance && ref.instance==sub_09e1360(ref.layer,0);
    }
    return false;
}

// @func 0x00737530
I32 sub_0737530(const Source* a,const Source* b)
{
    int first=current(a),second=current(b);
    return first!=second?first-second:a->field_28-b->field_28;
}

// @func 0x00737650
void Unk_1635820::sub_0737650(CameraControlAnimated* p)
{
    Unk_ProcessHandle h;
    assign(h,p);
    RECON_ASSERT((U32)field_308<at<U32>(this,0x30c),"m_size < m_allocSize",".\\corelib/containers/list-array.h","PushBack",0xc4);
    at<Unk_ProcessHandle*>(this,0x310)[field_308++]=h;
}

// @func 0x00737720
void Unk_1635820::sub_0737720(CameraControlAnimated* p)
{
    Unk_ProcessHandle h;
    assign(h,p);
    auto* handles=at<Unk_ProcessHandle*>(this,0x310);
    int found=-1;
    for (int i=0;i<field_308;i++)
        if (handles[i].m_pRec==h.m_pRec && handles[i].m_id==h.m_id) found=i;
    if (found>=0) handles[found]=handles[--field_308];
}

// @func 0x007377b0
void Unk_1635820::sub_07377b0(const Source* p)
{
    for (int i=0;i<field_308;i++) {
        auto* camera=(CameraControlAnimated*)resolve(at<Unk_ProcessHandle*>(this,0x310)[i]);
        if (camera && contains(camera->field_350,*p)) return; // tail call at 0x740f80
    }
    m_list.sub_0737000(p);
}

// @func 0x00737930
Unk_1635820::Unk_1635820() : field_308(0)
{
    auto* storage=(Unk_ProcessHandle*)((U8*)this+0x318);
    for (int i=0;i<16;i++) {
        storage[i].m_pRec=nullptr;
        storage[i].m_id=0;
    }
    at<U32>(this,0x30c)=16;
    at<Unk_ProcessHandle*>(this,0x310)=storage;
}

// @func 0x00737ad0
SimpleRef sub_0737ad0(const Source* s)
{
    if (s->field_1c==2) {
        auto* p=(NdGameObject*)Unk_ProcessFromHandle(s->m_pRec,s->m_pid);
        if (p) if (auto* control=sub_07dcc00(p)) {
            auto* layer=(const Unk_AnimSimpleLayer*)sub_09fab70(control,s->m_layerId);
            if (layer) return {p,layer,sub_09e1360(layer,s->field_18)};
        }
    }
    return {};
}

static void swapSources(Source& a,Source& b)
{
    Source tmp;
    copySource(tmp,a);
    copySource(a,b);
    copySource(b,tmp);
}

// Median-of-three partition. Defer the longer run on the supplied stack.
// @func 0x00737bb0
void sub_0737bb0(Source* a,I32 count,Compare compare,I32* stack,U32 size)
{
    // QuickSort from '.\\corelib/util/bigsort.h' (as in msg-mem): the insertion sort scans down to index 0,
    // and the bound is compared against the buffer size as passed, as in the original.
    int lo=0,hi=count-1,top=0;
    for (;;) {
        if (hi-lo<7) {
            for (int i=lo+1;i<=hi;i++) {
                Source s;
                copySource(s,a[i]);
                int j;
                for (j=i-1;j>=0;--j) {
                    if (compare(&a[j],&s)<=0) break;
                    copySource(a[j+1],a[j]);
                }
                copySource(a[j+1],s);
            }
            if (!top) return;
            hi=stack[top];
            lo=stack[top-1];
            top-=2;
            continue;
        }
        swapSources(a[(hi+lo)>>1],a[lo+1]);
        if (compare(a+lo,a+hi)>0) swapSources(a[lo],a[hi]);
        if (compare(a+lo+1,a+hi)>0) swapSources(a[lo+1],a[hi]);
        if (compare(a+lo,a+lo+1)>0) swapSources(a[lo],a[lo+1]);
        Source pivot;
        copySource(pivot,a[lo+1]);
        int i=lo+1,j=hi;
        for (;;) {
            do ++i; while (i<=j && compare(a+i,&pivot)<0);
            do --j; while (j>=i && compare(a+j,&pivot)>0);
            if (j<i) break;
            swapSources(a[i],a[j]);
        }
        copySource(a[lo+1],a[j]);
        copySource(a[j],pivot);
        top+=2;
        RECON_ASSERT(top<=(I32)size,"jstack <= (I32)bufferSize",".\\corelib/util/bigsort.h","QuickSort",79);
        if (hi-i+1>=j-lo) {
            stack[top]=hi; stack[top-1]=i;
            hi=j-1;
        } else {
            stack[top]=j-1; stack[top-1]=lo;
            lo=i;
        }
    }
}
