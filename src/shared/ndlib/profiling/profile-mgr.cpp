// profile-mgr.cpp
//
// TU 1223 (0xa81870..0xa849ce, 52 functions).  Reconstruction by o55-ndanim-16.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/profiling/profile-mgr.cpp
//
// The profile manager (one static instance, .bss 0x1771810, Unk_ProfileMgr in unk/profiling.h):
// CPU / GPU / third category tables filled from built-in descriptor tables on first access
// (sub_0a81b60), per-thread marker rings (sub_0a82150), and small lookups.  The name -> id map at
// 0x1773a30 is a corelib hash table guarded by a spin lock (sub_0a84640).  Many members are empty in
// this build.  Class and member names are placeholders except where the assert text names them.
//
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"     // RECON_ASSERT
#include "unk/memory.h"     // Unk_SpinLockAcquire / Unk_SpinLockRelease
#include "unk/profiling.h"

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/profiling/profile-mgr.cpp";

// The instance.  Accessed with rip-relative loads [V 0xa81b6c], so internal to this TU; its
// destructor is registered by the static initialiser.
static Unk_ProfileMgr g_1771810;

// @func 0x00a81870 sym=_ZL11sub_0a81870PcmPKcz
// @func 0x00a81930 sym=_ZL11sub_0a81930PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a81870, sub_0a81930)

inline Unk_ProfileLockedBlock::~Unk_ProfileLockedBlock()
{
    Unk_SpinLockAcquire(&m_lock);
    m_28 = 0;
    m_20 = 0;
    m_24 = 0;
    Unk_SpinLockRelease(&m_lock);
}

// @func 0x00a81a50 sym=_ZN14Unk_ProfileMgrD2Ev
// Destructor: only the two lock-guarded members (+0x110, then +0xd0) do work.
Unk_ProfileMgr::~Unk_ProfileMgr()
{
}

// 12-byte object at .bss 0x17717f8, constructed by the static initialiser [V 0xa84762].
// INFERRED file-local type: no other TU touches it.
struct Unk_Profile0c
{
    Unk_Profile0c();
    uint32_t m_00;
    uint16_t m_04;
    uint8_t  m_06;
    uint8_t  pad_07;
    float    m_08;
};

// @func 0x00a81b40 sym=_ZN13Unk_Profile0cC2Ev
// No caller (the static initialiser inlines it).
Unk_Profile0c::Unk_Profile0c()
{
    m_06 = 0;
    m_04 = 0;
    m_00 = 0;
    m_08 = 40.0f;
}

// @func 0x00a81b60
// The profiler: filled on first use (CPU category count still 0).
void* sub_0a81b60(void)
{
    if (g_1771810.m_a08 == 0)
        sub_0a81c30(&g_1771810);
    return &g_1771810;
}

// @func 0x00a81c20
uint32_t sub_0a81c20(void* pProfiler)
{
    return ((Unk_ProfileMgr*)pProfiler)->m_a08;
}

// @func 0x00a81c30
// Fills the CPU categories from the 41 built-in descriptors, then the GPU ones from TU 1228.
void sub_0a81c30(void* pProfiler)
{
    sub_0a81d60(pProfiler, g_14ee090, 41);
    sub_0a81ec0(pProfiler, sub_0a85af0(), sub_0a85ae0());
}

// @func 0x00a81cd0
// Empty in this build; no caller in the image, so its arguments are UNRESOLVED.
void sub_0a81cd0() {}

// @func 0x00a81ce0
// Empty; no caller, arguments UNRESOLVED.
void sub_0a81ce0() {}

// @func 0x00a81cf0
// Empty; no caller, arguments UNRESOLVED.
void sub_0a81cf0() {}

// @func 0x00a81d00
// Empty; no caller, arguments UNRESOLVED.
void sub_0a81d00() {}

// @func 0x00a81d10
// Empty; no caller, arguments UNRESOLVED.
void sub_0a81d10() {}

// @func 0x00a81d20
// CPU counterpart of AppendGpuCategory without its asserts.
void sub_0a81d20(void* pProfiler, const Unk_ProfileCategory* category)
{
    Unk_ProfileMgr* pMgr = (Unk_ProfileMgr*)pProfiler;
    pMgr->m_408[category->m_category] = *category;
    uint32_t count = category->m_category + 1;
    if (pMgr->m_a08 < count)
        pMgr->m_a08 = count;
}

// @func 0x00a81d60
void sub_0a81d60(void* pProfiler, const Unk_ProfileCategory* categories, uint32_t count)
{
    for (; count != 0; count--, categories++)
        sub_0a81d20(pProfiler, categories);
}

// @func 0x00a81dc0
void AppendGpuCategory(void* pProfiler, const Unk_ProfileCategory* category)
{
    Unk_ProfileMgr* pMgr = (Unk_ProfileMgr*)pProfiler;
    RECON_ASSERT(pMgr->m_gpuCategories < 0x80, "m_gpuCategories < kProfileGpuCategoryMaximum", s_file,
                 "AppendGpuCategory", 0x175);
    RECON_ASSERT(category->m_category < 0x80, "category->m_category < kProfileGpuCategoryMaximum", s_file,
                 "AppendGpuCategory", 0x176);
    RECON_ASSERT(category->m_pName != NULL, "category->m_pName", s_file, "AppendGpuCategory", 0x178);
    pMgr->m_a10[category->m_category] = *category;
    uint32_t count = category->m_category + 1;
    if (pMgr->m_gpuCategories < count)
        pMgr->m_gpuCategories = count;
}

// @func 0x00a81ec0
void sub_0a81ec0(void* pProfiler, const Unk_ProfileCategory* categories, uint32_t count)
{
    for (; count != 0; count--)
        AppendGpuCategory(pProfiler, categories++);
}

// @func 0x00a82130
// Empty in this build (caller render-mgr.cpp passes the profiler).
void sub_0a82130(void* pProfiler)
{
    (void)pProfiler;
}

// @func 0x00a82140
// Empty; no caller, arguments UNRESOLVED.
void sub_0a82140() {}

// @func 0x00a82150
// Next marker of the thread's ring, reset; NULL when the thread has no ring, profiling is off or
// the ring has no storage.  The final NULL test is in the image [V 0xa821bc].
Unk_ProfileMarker* sub_0a82150(void* pProfiler, uint8_t thread)
{
    Unk_ProfileMgr* pMgr = (Unk_ProfileMgr*)pProfiler;
    if (thread >= pMgr->m_150)
        return NULL;
    Unk_ProfileMarkerRing* pRing = pMgr->m_158[thread];
    if (pRing == NULL)
        return NULL;
    if (!pMgr->m_3ec)
        return NULL;
    if (pRing->m_00 == NULL)
        return NULL;
    uint64_t index = pRing->m_18;
    pRing->m_18 = (index + 1) % pRing->m_08;
    Unk_ProfileMarker* pMarker = &pRing->m_00[index];
    if (pRing->m_10 < pRing->m_08)
        pRing->m_10++;
    if (pMarker == NULL)
        return NULL;
    pMarker->m_pName = NULL;
    pMarker->m_end = ~0ull;
    pMarker->m_start = ~0ull;
    pMarker->m_jobId = 0;
    pMarker->field_18 = 0;
    pMarker->field_28 = 0;
    return pMarker;
}

// @func 0x00a82200
// Next 0x48-byte record of the range; when full, the last one is returned again.
Unk_ProfileItem48* sub_0a82200(void* pProfiler)
{
    Unk_ProfileItemRange* pRange = ((Unk_ProfileMgr*)pProfiler)->m_2f0;
    if (pRange == NULL)
        return NULL;
    Unk_ProfileItem48* p = pRange->m_08;
    if (p < pRange->m_10)
    {
        pRange->m_08 = p + 1;
        return p;
    }
    return pRange->m_10 - 1;
}

// @func 0x00a82230
// Takes the next record of the m_3a8 ring under the m_3c0 lock and clears it.
Unk_ProfileEvent78* sub_0a82230(void* pProfiler)
{
    Unk_ProfileMgr* pMgr = (Unk_ProfileMgr*)pProfiler;
    if (pMgr->m_3a8 == NULL)
        return NULL;
    if (!pMgr->m_3ec)
        return NULL;
    Unk_SpinLockAcquire(&pMgr->m_3c0);
    Unk_ProfileEvent78* p = sub_0a85630(pMgr->m_3a8);
    if (p != NULL)
    {
        p->m_24 = 0;
        p->m_28 = 0;
        p->m_2c = 0;
        p->m_10[0] = 0;
        p->m_10[1] = 0;
        p->m_20 = 0;
        p->m_50[0] = 0;
        p->m_50[1] = 0;
        p->m_60 = 0;
    }
    Unk_SpinLockRelease(&pMgr->m_3c0);
    return p;
}

// @func 0x00a82300
// Returns 0 in this build (caller profile-cpu.cpp 0xa866d0 ignores the value; return type
// UNRESOLVED beyond "32-bit zero").
int32_t sub_0a82300(void* pProfiler, const char* text)
{
    (void)pProfiler;
    (void)text;
    return 0;
}

// @func 0x00a82310
// Empty; no caller, arguments UNRESOLVED.
void sub_0a82310() {}

// @func 0x00a82320
// Empty; no caller, arguments UNRESOLVED.
void sub_0a82320() {}

// @func 0x00a827e0
// Empty; no caller, arguments UNRESOLVED.
void sub_0a827e0() {}

// @func 0x00a827f0
uint32_t sub_0a827f0(void* pProfiler)
{
    return ((Unk_ProfileMgr*)pProfiler)->m_gpuCategories;
}

// @func 0x00a82800
uint32_t sub_0a82800(void* pProfiler)
{
    return ((Unk_ProfileMgr*)pProfiler)->m_2218;
}

// @func 0x00a82810
// CPU category `id`, or the fallback entry (id is signed: `js` [V 0xa82819]).
const Unk_ProfileCategory* sub_0a82810(void* pProfiler, int32_t id)
{
    Unk_ProfileMgr* pMgr = (Unk_ProfileMgr*)pProfiler;
    if (id >= 0 && (uint32_t)id < pMgr->m_a08)
        return &pMgr->m_408[id];
    return &g_1525da8;
}

// @func 0x00a82840
const Unk_ProfileCategory* sub_0a82840(void* pProfiler, int32_t id)
{
    Unk_ProfileMgr* pMgr = (Unk_ProfileMgr*)pProfiler;
    if (id >= 0 && (uint32_t)id < pMgr->m_gpuCategories)
        return &pMgr->m_a10[id];
    return &g_1525dc0;
}

// @func 0x00a82870
const Unk_ProfileCategory* sub_0a82870(void* pProfiler, int32_t id)
{
    Unk_ProfileMgr* pMgr = (Unk_ProfileMgr*)pProfiler;
    if (id >= 0 && (uint32_t)id < pMgr->m_2218)
        return &pMgr->m_1618[id];
    return &g_1525dd8;
}

// @func 0x00a82930
// Empty in this build (profile-cpu.cpp 0xa867b0 tail-calls it with its scope object).
void sub_0a82930(void* p)
{
    (void)p;
}

// @func 0x00a82940
// Empty; no caller, arguments UNRESOLVED.
void sub_0a82940() {}

// @func 0x00a82950
// Returns 0; no caller, arguments and return type UNRESOLVED.
int32_t sub_0a82950() { return 0; }

// @func 0x00a82960
// Returns 0; no caller, arguments and return type UNRESOLVED.
int32_t sub_0a82960() { return 0; }

// @func 0x00a83bf0
const char* sub_0a83bf0(int32_t code)
{
    // The table at 0x14ee470 is the compiler's lookup table for this switch.
    switch (code) {
    case 0: return "Job buffer too small";
    case 1: return "Profile buffer too small for multiple frames";
    case 2: return "Profile buffer too small for even one frame";
    }
    return "Unknown error";
}

// @func 0x00a84610
// Empty; no caller, arguments UNRESOLVED.
void sub_0a84610() {}

// @func 0x00a84620
uint32_t sub_0a84620(uint64_t key)
{
    return sub_0a84640(&g_1773a30, key);
}

// @func 0x00a84640
// Id stored for `key`, or 0; the table is read under the map's lock while the map is in use.
uint32_t sub_0a84640(Unk_ProfileNameMap* pMap, uint64_t key)
{
    uint32_t value = 0;
    if (pMap->m_70)
    {
        Unk_SpinLockAcquire(&pMap->m_lock);
        Unk_HashTable<uint64_t, uint32_t>::Node* pEnd = pMap->m_table.EndNode();
        Unk_HashTable<uint64_t, uint32_t>::Iter it = pMap->m_table.Find(key);
        value = 0;
        if (it.node != pEnd)
            value = it.node->value;
        Unk_SpinLockRelease(&pMap->m_lock);
    }
    return value;
}

// @func 0x00a84730
// Empty; no caller, arguments UNRESOLVED.
void sub_0a84730() {}

#include "unk/profile-job-trace.h"
using namespace Trace1223;

// @func 0x00a81f00
void sub_0a81f00(Unk_ProfileMgr* mgr) {
    auto p=(U8*)mgr;
    for (unsigned offset=0xd0;offset<=0x110;offset+=0x40) {
        auto b=p+offset;
        __atomic_exchange_n((I64*)b,0,__ATOMIC_SEQ_CST);
        *(U64*)(b+16)=0;
        __builtin_memset(b+32,0,12);
        __builtin_memset(b+48,0,12);
    }
    mgr->m_150=0;
    new(p+0x1f0) HeapArena();
    clearSample(mgr);
    new(p+0x2b8) ProfileNugget(0,(void*)"PPU Profile Root");
    __builtin_memset(p+0x2f0,0,24);
    auto gpu=(ProfileQueryName*)(p+0x350);
    sub_0a85ce0(gpu,0,"GPU Profile Root");
    __builtin_memset(p+0x360,0,36);
    __builtin_memset(p+0x388,0,24);
    __atomic_exchange_n(&mgr->m_3c0,0,__ATOMIC_SEQ_CST);
    *(U64*)(p+0x3d0)=0;
    *(U64*)(p+0x3e0)=0;
    *(U32*)(p+0x3e8)=1;
    p[0x3ec]=p[0x3ed]=0;
    *(I32*)(p+0x3f0)=-1;
    *(U32*)(p+0x3f4)=0;
    mgr->m_a08=mgr->m_gpuCategories=mgr->m_2218=0;
    *(ProfileQueryName**)(p+0x360)=gpu;
    __builtin_memset(mgr->m_158,0,96);
    __builtin_memset(p+0x308,0,72);
}

// @func 0x00a82330
void sub_0a82330(Unk_ProfileMgr* mgr) {
    clearSample(mgr);
    clearRows(mgr);
}

// @func 0x00a827c0
bool sub_0a827c0(Entry* e,int,void* context) {
    auto search=(Search*)context;
    if (e->field_08!=10 || e->field_10!=search->id) return true;
    search->timestamp=e->field_00;
    return false;
}

// @func 0x00a824e0
void sub_0a824e0(Unk_ProfileMgr* mgr,TraceFn visit,Entry* from,void* context) {
    Entry* current[6]={};
    for (unsigned i=0;i<mgr->m_150;++i) {
        auto ring=trace(i);
        auto e=ring.latest();
        while (e && e!=from && e->field_00>from->field_00) e=ring.previous(e);
        current[i]=e==from ? ring.previous(e) : e;
    }
    for (;;) {
        int thread=-1;
        U64 newest=0;
        for (unsigned i=0;i<mgr->m_150;++i)
            if (current[i] && current[i]->field_00>newest) {
                newest=current[i]->field_00;
                thread=i;
            }
        if (thread<0) return;
        auto e=current[thread];
        RECON_ASSERT(e,"pMostElement",s_file,"StepBackThroughJobTrace",1399);
        if (!visit(e,thread,context)) return;
        current[thread]=trace(thread).previous(e);
    }
}

// @func 0x00a823f0
void sub_0a823f0(Unk_ProfileMgr* mgr,const JobSample* sample,U8 thread) {
    auto p=(U8*)mgr;
    __builtin_memcpy(p+0x258,sample,0x4c);
    auto start=sample->first;
    *(U64*)(p+0x2a8)=0;
    p[0x2b0]=thread;
    if (start->field_18) {
        Search s={start->field_18,0};
        sub_0a824e0(mgr,sub_0a827c0,start,&s);
        *(U64*)(p+0x2a8)=s.timestamp;
    }
    auto name=descriptor(start);
    auto& previous=*(Unk_JobNameRecord**)(p+0x250);
    if (previous!=name) {
        previous=name;
        clearRows(mgr);
    }
}
// The category loop has no observable per-entry work in this build.

// @func 0x00a828a0
void sub_0a828a0(Unk_ProfileMgr* mgr) {
    ScopedTempAllocator temp("",0,"");
    for (U32 remaining=mgr->m_a08;remaining;--remaining) {}
}

// @func 0x00a82970
void sub_0a82970(JobSample* s,Entry* first,Entry* last,U64 key,I32 priority,U64 target,I32 category) {
    s->first=first; s->last=last; s->key=key;
    s->priority=priority;
    s->start=first->field_00; s->end=last->field_00;
    s->target=target; s->category=category;
    auto a=descriptor(first),b=descriptor(last);
    RECON_ASSERT(a,"pStartDesc",s_file,"JobSample",907);
    RECON_ASSERT(b,"pEndDesc",s_file,"JobSample",908);
}

// @func 0x00a82a30
void sub_0a82a30(JobSample* s,Entry* first,U64 until,U64 key,I32 priority,U64 target,I32 category) {
    s->first=first; s->last=nullptr; s->key=key;
    s->priority=priority;
    s->start=first->field_00; s->end=until;
    s->target=target; s->category=category;
    RECON_ASSERT(descriptor(first),"pStartDesc",s_file,"JobSample",929);
}

// @func 0x00a82df0
JobSample sub_0a82df0(int thread,const Range* range,U64* flags) {
    JobSample s={};
    s.clear();
    auto ring=trace(thread);
    Entry *start=nullptr,*end=nullptr;
    U64 key=0,target=~U64(0);
    int priority=-1,category=-1;
    for (auto e=ring.latest();e;e=ring.previous(e)) {
        auto prev=ring.previous(e);
        if (e->field_08==13 || e->field_08==14) key=e->field_10;
        if (starts(e)) {
            if (e->field_00>range->end) {
                start=end=nullptr;
                key=0;
                continue;
            }
            start=e;
            if (prev && prev->field_08==4) {
                priority=int8_t(prev->field_18);
                category=int8_t(prev->field_18>>8);
                target=prev->field_20;
            }
        } else if (ends(e)) {
            if (e->field_00<range->start) break;
            end=e;
            auto next=ring.next(e);
            if (next && next->field_08==17) s.perf(next);
        }
    }
    if (!start) *flags|=1;
    else if (end) sub_0a82970(&s,start,end,key,priority,target,category);
    else sub_0a82a30(&s,start,range->end,key,priority,target,category);
    return s;
}

// @func 0x00a83440
JobSample sub_0a83440(const JobSample* prior,int thread,const Range* range) {
    JobSample s={};
    s.clear();
    auto ring=trace(thread);
    if (!ring.base || !prior->last) return s;
    auto start=ring.next(prior->last);
    while (start && !starts(start)) start=ring.next(start);
    if (!start) return s;
    auto pull=ring.previous(start);
    if (pull->field_08==19) pull=ring.previous(pull);
    RECON_ASSERT(pull->field_08==4,"pPullElement->m_type == ndjob::kPulledJobFromJobArray",s_file,"GetNextJobSample",1056);
    int priority=int8_t(pull->field_18);
    RECON_ASSERT(priority!=-1,"jobPriority != ndjob::kPriorityInvalid",s_file,"GetNextJobSample",1060);
    if (start->field_00>range->end) return s;
    auto end=ring.next(start);
    while (end && !ends(end)) end=ring.next(end);
    if (!end) return s;
    U64 key=0;
    for (auto e=ring.next(end);e && !starts(e);e=ring.next(e)) {
        if (e->field_08==17) s.perf(e);
        if ((e->field_08==13 || e->field_08==14) && e->field_10) {
            key=e->field_10;
            break;
        }
    }
    RECON_ASSERT(priority!=-1,"jobPriority != ndjob::kPriorityInvalid",s_file,"GetNextJobSample",1125);
    sub_0a82970(&s,start,end,key,priority,pull->field_20,int8_t(pull->field_18>>8));
    return s;
}

// @func 0x00a82aa0
void sub_0a82aa0(Unk_ProfileMgr* mgr,JobFn visit,const Range* range,void* context) {
    JobSample sample[6];
    U64 flags=0;
    for (unsigned i=0;i<mgr->m_150;++i) sample[i]=sub_0a82df0(i,range,&flags);
    for (;;) {
        int thread=-1;
        U64 time=~U64(0);
        for (unsigned i=0;i<mgr->m_150;++i)
            if (sample[i].ready() && sample[i].start<=time) {
                time=sample[i].start;
                thread=i;
            }
        if (thread<0 || !visit(&sample[thread],thread,context)) return;
        sample[thread]=sub_0a83440(&sample[thread],thread,range);
    }
}

// @func 0x00a83c10
void sub_0a83c10(Unk_ProfileMgr* mgr,MarkerFn marker,JobFn job,const Range* range,
                  U64* status,void* context) {
    JobSample sample[6];
    Marker* current[6];
    for (unsigned i=0;i<mgr->m_150;++i) {
        U64 flags=0;
        sample[i]=sub_0a82df0(i,range,&flags);
        current[i]=firstMarker(i,range,&flags);
        *status|=flags;
    }
    for (;;) {
        Marker* m=nullptr;
        JobSample* j=nullptr;
        int thread=-1;
        U64 time=~U64(0);
        for (unsigned i=0;i<mgr->m_150;++i) {
            if (current[i] && current[i]->m_start<time) {
                m=current[i]; j=nullptr; thread=i; time=m->m_start;
            }
            if (sample[i].ready() && sample[i].start<=time) {
                j=sample+i; m=nullptr; thread=i; time=j->start;
            }
        }
        if (thread<0) return;
        RECON_ASSERT(!(m && j),"!(pLeastProfileSample && pLeastJobSample)",s_file,"ForAllTimingSamples",1324);
        if (m) {
            if (!marker(m,thread,context)) return;
            current[thread]=nextMarker(thread,m,range);
        } else {
            if (!job(j,thread,context)) return;
            *j=sub_0a83440(j,thread,range);
        }
    }
}

// The compiler handles destructor registration for the TU's static manager.
alignas(Unk_Profile0c) static U8 g_17717f8[sizeof(Unk_Profile0c)];

// @func 0x00a84740
void sub_0a84740() {
    new(g_17717f8) Unk_Profile0c();
    sub_0a81f00(&g_1771810);
    U8* map=(U8*)&g_1773a30;
    *(U32*)(map+0x3c)=0;
    map[0x40]=0;
    __builtin_memset(map,0,16);
    __atomic_exchange_n(&g_1773a30.m_lock,0,__ATOMIC_SEQ_CST);
    g_1773a30.m_60=0;
    g_1773a30.m_70=false;
}
