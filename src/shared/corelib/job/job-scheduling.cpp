// TU 1533, 0xc87310..0xc89b72 (8 functions), reconstructed by pending7. c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/job/job-scheduling.cpp
#include "unk/job-scheduling.h"
#include <x86intrin.h>

namespace Scheduling1533 {
static const char file[] = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/job/job-scheduling.cpp";

// The queued record shares offsets 0..0x6f with the running worker.
struct Suspended {
    Unk_JobDesc job;
    U64 affinity;
    U32 priority, pad;
    I64 id;
    U64 started;
    U8 worker, pad61[7];
    Unk_Fiber* fiber;
    U8 unused[16];
};
struct Woken {
    U64 count, available[6];
    Suspended* jobs;
};
struct WaitNode {
    Unk_JobArray* array;
    WaitNode* next;
    U8 pad[112];
};
static_assert(sizeof(Suspended)==0x80 && sizeof(WaitNode)==0x80, "job pool strides");

static Woken& woken(Unk_JobQueue& q)
{
    return *reinterpret_cast<Woken*>(&q.field_0038[1024]);
}

static U64* available(Unk_JobQueue& q)
{
    return reinterpret_cast<U64*>(q.pad_0008);
}

static Suspended& pending(U64 worker)
{
    return reinterpret_cast<Suspended*>(g_1aa4780->pad_0780)[worker];
}

static U64 bit(U64 i) { return U64(1) << (i & 63); }

static void adjust(U64* counts, U64 mask, int delta)
{
    for (U64 i=0; i<g_1aa4780->field_0100; ++i)
        if (mask & bit(i)) counts[i]+=delta;
}

static void clearWait(Unk_JobArray* arr)
{
    arr->field_20=arr->field_28=0;
    arr->field_30=arr->pad_34=0;
}

static void clearWait(Unk_JobDesc& job, int i)
{
    job.field_10[i+1]=job.field_10[i+3]=0;
    job.field_38 &= ~(U64(3) << (2*i));
}

static void schedule(const Suspended& entry)
{
    Woken& q=woken(g_1aa4780->field_4f10[entry.priority]);
    RECON_ASSERT(q.count<256, "pShedData->m_numWokenUpJobs < kMaxWaitingJobs",
                 file, "ScheduleWokenUpJob", 0x159);
    __builtin_memcpy(&q.jobs[q.count++], &entry, 0x70);
    adjust(q.available, entry.affinity, 1);
    sub_0c89bd0();
}

static void block(const Suspended& entry)
{
    sub_0c68a10();
    auto* js=g_1aa4780;
    RECON_ASSERT(js->field_4ee0<256, "pWaitData->m_numWaitingJobs < kMaxWaitingJobs",
                 file, "AddJobToWaitData", 0x181);
    auto* jobs=static_cast<Suspended*>(js->field_4ed8);
    __builtin_memcpy(&jobs[js->field_4ee0++], &entry, 0x70);
    sub_0c89bd0();
    sub_0c68a10();
}

static U64* fiberMask(bool large)
{
    return reinterpret_cast<U64*>(g_1aa4780->field_4de0)+(large ? 16 : 0);
}
}
using namespace Scheduling1533;


// @func 0x00c87310
bool sub_0c87310(Unk_JobArray* arr, bool append)
{
    sub_0c68a10();
    auto* js=g_1aa4780;
    auto& q=js->field_4f10[arr->field_4c];
    if (q.field_0000>=1024) return false;
    if (!append)
        for (U64 i=q.field_0000; i; --i) q.field_0038[i]=q.field_0038[i-1];
    q.field_0038[append ? q.field_0000 : 0]=arr;
    ++q.field_0000;
    adjust(available(q),arr->field_38,1);
    if (js->field_0059) {
        Lock(&js->field_0060, ~0u);
        Broadcast(&js->field_0080, &js->field_0060);
        Unlock(&js->field_0060);
    }
    sub_0c68a10();
    return true;
}


// @func 0x00c87430
bool sub_0c87430(Unk_JobArray* arr)
{
    sub_0c68a10();
    auto& q=g_1aa4780->field_4f10[arr->field_4c];
    U64 i=0;
    while (i<q.field_0000 && q.field_0038[i]!=arr) ++i;
    bool found=i<q.field_0000;
    if (found) {
        --q.field_0000;
        for (; i<q.field_0000; ++i) q.field_0038[i]=q.field_0038[i+1];
        adjust(available(q),arr->field_38,-1);
    }
    sub_0c68a10();
    return found;
}


// @func 0x00c87500
void sub_0c87500(Unk_JobArray* arr)
{
    sub_0c78470(&g_1aa4780->field_0ce0,arr->field_40);
    auto& pool=g_1aa4780->field_0c30;
    Unk_SpinLockAcquire(&pool.field_00.m_word);
    U64 i=arr-pool.field_a0;
    arr->field_00=arr->field_04=arr->field_08=arr->pad_0c=0;
    pool.field_20[i/64] &= ~bit(i);
    Unk_SpinLockRelease(&pool.field_00.m_word);
}


// @func 0x00c875d0
bool sub_0c875d0(I64 value, I64 target, U32 mode)
{
    return mode==0 ? value==target : mode==1 && value<=target;
}


// @func 0x00c875f0
void sub_0c875f0(Unk_JobHandle* counter, I64 value)
{
    sub_0c68a10();
    auto* js=g_1aa4780;
    auto* jobs=static_cast<Suspended*>(js->field_4ed8);
    for (U64 j=0; j<js->field_4ee0;) {
        auto& job=jobs[j].job;
        bool ready=true;
        for (int i=0; i<2; ++i) {
            U64 wait=job.field_10[1+i];
            if (wait==(U64)counter && sub_0c875d0(value,job.field_10[3+i],(job.field_38>>(2*i))&3)) {
                if (!(job.field_38&0x100)) clearWait(job,i);
            } else if (wait) ready=false;
        }
        if (!ready) { ++j; continue; }
        schedule(jobs[j]);
        jobs[j]=jobs[--js->field_4ee0];
    }
    auto& pool=js->field_4e90;
    WaitNode* prev=nullptr;
    auto* node=static_cast<WaitNode*>(js->field_4ed0);
    while (node) {
        auto* next=node->next;
        auto* arr=node->array;
        if (arr->field_20==(U64)counter && sub_0c875d0(value,arr->field_28,arr->field_30)) {
            if (prev) prev->next=next;
            else js->field_4ed0=next;
            clearWait(arr);
            sub_0c87310(arr,false);
            Unk_SpinLockAcquire(&pool.field_00.m_word);
            pool.field_20[0] &= ~bit(node-static_cast<WaitNode*>(pool.field_28));
            Unk_SpinLockRelease(&pool.field_00.m_word);
        } else prev=node;
        node=next;
    }
    sub_0c68a10();
}


// @func 0x00c87b00
Unk_Fiber* sub_0c87b00(U32 large)
{
    U64 index=sub_0c89bd0();
    auto* js=g_1aa4780;
    auto& worker=js->field_0180[index];
    if (!(U8)large) {
        auto* mask=fiberMask(false);
        U64 i=sub_0b1f270(mask);
        if (i<js->field_4dd0) {
            mask[i/64] |= bit(i);
            worker.field_88=i;
            worker.field_90=0;
            return &js->field_4dc0[i];
        }
    }
    auto* mask=fiberMask(true);
    for (U64 k=0; k<2; ++k) {
        if (!~mask[k]) continue;
        U64 i=k*64+__builtin_ctzll(~mask[k]);
        mask[k] |= bit(i);
        worker.field_88=i;
        worker.field_90=1;
        return &js->field_4dc8[i];
    }
    return nullptr; // guard exhausted large-fiber pool (original assumes a free bit)
}

namespace Scheduling1533 {
static void reportWait(bool array, Unk_JobHandle* handle, I32 target)
{
    char name[128], path[128];
    sub_0c84610(6);
    auto* fn=handle->field_10 ? sub_0c84080(handle->field_10,name,128) : "<null>";
    auto* src=handle->field_00 ? sub_0c86b50(handle->field_00,path,128) : "<null>";
    U64 ticks=__rdtsc()-handle->field_18;
    float age=float(ticks/g_153d958)+float(ticks%g_153d958)/float(g_153d958);
    sub_0c84a70(array ?
        "JobArray waiting on counter [0x%010llX] to be '%d' allocated from %s %s:%d (%.4f)\n" :
        "on counter [0x%010llX] to be '%d' allocated from %s %s:%d (%.4f)\n",
        (unsigned long long)handle,target,fn,src,(I32)handle->field_08,age);
}

static void checkDeadlock()
{
    auto* js=g_1aa4780;
    for (U64 i=0; i<js->field_0100; ++i) {
        Unk_JobDesc desc;
        if (sub_0c6b310(i,&desc)) {
            for (auto& t: js->field_0a80) t=__rdtsc();
            sub_0c823f0(1);
            return;
        }
    }

    sub_0c89d50("");
    sub_0c89c50("CheckForDeadlock");
    sub_0c89d90("");
    sub_0c84610(6);
    sub_0c84a70("\n===================== RECENT JOB TRACE ========================\n");
    sub_0c6c750(100,6);
    sub_0c84610(6);
    sub_0c84a70("\n===================== WAITING JOB ARRAYS =====================\n");
    for (auto* p=static_cast<WaitNode*>(js->field_4ed0); p; p=p->next)
        reportWait(true,(Unk_JobHandle*)p->array->field_20,p->array->field_28);
    sub_0c84610(6);
    sub_0c84a70("\n===================== WAITING JOBS ===========================\n");
    for (U64 i=0; i<js->field_4ee0; ++i) {
        auto& entry=static_cast<Suspended*>(js->field_4ed8)[i];
        auto* name=sub_0c695a0(entry.job.field_00);
        sub_0c84610(6);
        sub_0c84a70("Job %s [%d] waiting ",name ? name->field_00 : "<<<BARRIER>>>",(I32)entry.id);
        int k=entry.job.field_10[1] ? 1 : 2;
        reportWait(false,(Unk_JobHandle*)entry.job.field_10[k],entry.job.field_10[k+2]);
    }
    sub_0c84610(6);
    sub_0c84a70("Job System has been inactive with a waiting job for more than 10 seconds.\n");
    RECON_ASSERTF(sub_0c86d70(),nullptr,file,"CheckForDeadlock",0x2ea,"Job System Deadlock Detected");
    js->field_0a80[sub_0c89bd0()]=__rdtsc();
    sub_0c89db0();
    sub_0c89c70();
    sub_0c89d70();
}

static bool hasWork(U64 i)
{
    if (pending(i).job.field_00) return true;
    for (int p=0; p<8; ++p) {
        auto& q=g_1aa4780->field_4f10[p];
        if (__atomic_load_n(available(q)+i,__ATOMIC_RELAXED) ||
            __atomic_load_n(woken(q).available+i,__ATOMIC_RELAXED)) return true;
    }
    return false;
}

static void waitForWork()
{
    U64 threshold=g_153d958*10;
    U64 i=sub_0c89bd0();
    auto* js=g_1aa4780;
    __atomic_sub_fetch(&js->field_4f50,1,__ATOMIC_SEQ_CST);
    U64 idle=0;
    while (!__atomic_load_n(&js->field_0058,__ATOMIC_RELAXED) && !hasWork(i)) {
        if (js->field_0059 && idle>=1000) {
            Lock(&js->field_0060,~0u);
            if (js->field_0059) Wait(&js->field_0080,&js->field_0060,10);
            Unlock(&js->field_0060);
        } else _mm_pause();
        ++idle;
        if (i<=3) {
            I64 elapsed=__rdtsc()-js->field_0a80[i];
            if (elapsed>0 && U64(elapsed)>threshold) checkDeadlock();
        }
    }
    __atomic_add_fetch(&js->field_4f50,1,__ATOMIC_SEQ_CST);
}

static void queueWaitingArray(Unk_JobArray* arr)
{
    sub_0c87430(arr);
    sub_0c68a10();
    auto* js=g_1aa4780;
    auto& pool=js->field_4e90;
    Unk_SpinLockAcquire(&pool.field_00.m_word);
    U64 free=~pool.field_20[0];
    U64 i=free ? __builtin_ctzll(free) : 64;
    if (i<pool.field_30) pool.field_20[0] |= bit(i);
    Unk_SpinLockRelease(&pool.field_00.m_word);
    if (i<pool.field_30) {
        WaitNode* node=static_cast<WaitNode*>(pool.field_28)+i;
        node->array=arr;
        node->next=static_cast<WaitNode*>(js->field_4ed0);
        js->field_4ed0=node;
    } else {
        // Preserve the array if the wait pool unexpectedly fills.
        sub_0c87310(arr,true);
    }
    sub_0c68a10();
}

static I64 readValue(U64 address)
{
    auto* handle=reinterpret_cast<Unk_JobHandle*>(address);
    return __atomic_load_n(&handle->field_20,__ATOMIC_RELAXED);
}

static bool choose(U64 worker, Suspended& out)
{
    auto* js=g_1aa4780;
    auto& handoff=pending(worker);
    if (handoff.job.field_00) {
        out=handoff;
        handoff={};
        handoff.priority=~0u;
        handoff.worker=0xff;
        return true;
    }
    for (int p=0; p<8; ++p) {
        auto& q=js->field_4f10[p];
        auto& wake=woken(q);
        if (!available(q)[worker] && !wake.available[worker]) continue;
        for (U64 i=0; i<wake.count; ++i) {
            if (!(wake.jobs[i].affinity&bit(worker))) continue;
            out=wake.jobs[i];
            adjust(wake.available,out.affinity,-1);
            wake.jobs[i]=wake.jobs[--wake.count];
            return true;
        }
        for (U64 i=0; i<q.field_0000; ++i) {
            auto* arr=q.field_0038[i];
            if (!arr->field_08) {
                sub_0c87430(arr);
                sub_0c87500(arr);
                return false;
            }
            if (arr->field_20) {
                if (!sub_0c875d0(readValue(arr->field_20),arr->field_28,arr->field_30)) {
                    queueWaitingArray(arr);
                    break;
                }
                clearWait(arr);
            }
            if (!(arr->field_38&bit(worker))) continue;
            if (arr->field_08>0) {
                --arr->field_08;
                out.job=arr->field_10[arr->field_00++];
                if (arr->field_00>=arr->field_18) arr->field_00-=arr->field_18;
            }
            out.affinity=arr->field_38;
            out.priority=arr->field_4c;
            out.started=arr->field_50;
            out.worker=arr->field_58;
            out.id=__atomic_fetch_add(&js->field_4f20,1,__ATOMIC_SEQ_CST);
            if (out.id==0x400000000000LL)
                __atomic_exchange_n(&js->field_4f20,0x1001,__ATOMIC_SEQ_CST);
            return true;
        }
    }
    return false;
}

static void resetWorker(Unk_JobWorker& w, bool releaseFiber)
{
    w.field_00={};
    w.field_40=0;
    w.field_48=~0u;
    w.field_50=w.field_58=0;
    w.field_60=0xff;
    w.field_68=0;
    if (releaseFiber) {
        w.field_80=w.field_88=-1;
        w.field_90=0;
        for (auto& value : w.field_98) value=0;
    }
}

static bool changeFiber(const Suspended& entry)
{
    U64 i=sub_0c89bd0();
    auto* js=g_1aa4780;
    auto& w=js->field_0180[i];
    sub_0c89c90("");
    sub_0c89bd0();
    bool large=(entry.job.field_38&16)!=0;
    bool oldLarge=w.field_90;
    if (!large && oldLarge) {
        U64 used=0;
        for (int k=0; k<16; ++k) used+=__builtin_popcountll(fiberMask(false)[k]);
        if (used==js->field_4dd0) {
            sub_0c89cb0();
            return false;
        }
    }
    U64 old=w.field_88;
    resetWorker(w,true);
    auto* next=sub_0c87b00(large);
    if (!next) RECON_TRAP();
    fiberMask(oldLarge)[old/64] &= ~bit(old);
    __builtin_memcpy(&pending(i),&entry,0x70);
    sub_0c89bd0();
    SwitchToFiber(next);
    sub_0c89cb0();
    return true;
}

static void finishJob()
{
    auto* js=g_1aa4780;
    auto& w=js->field_0180[sub_0c89bd0()];
    resetWorker(w,false);
    if (w.field_80<0) return;
    sub_0c89d10("");
    U64 slot=w.field_80;
    w.field_80=-1;
    __builtin_memset(&js->field_0d70[slot],0,0x38);
    js->field_4d70[slot/64] &= ~bit(slot);
    sub_0c89d30();
}
}


// @func 0x00c87c10
void sub_0c87c10()
{
    auto* js=g_1aa4780;
    while (!js->field_0058) {
        waitForWork();
        sub_0c89c50("ChooseJob");
        Suspended entry={};
        if (!choose(sub_0c89bd0(),entry)) {
            sub_0c89c70();
            continue;
        }
        U64 index=sub_0c89bd0();
        auto& job=entry.job;
        for (int k=0; k<2; ++k) {
            U64 wait=job.field_10[k+1];
            if (wait && sub_0c875d0(readValue(wait),job.field_10[3+k],(job.field_38>>(2*k))&3))
                clearWait(job,k);
        }
        if (job.field_10[1] || job.field_10[2]) {
            block(entry);
            sub_0c89c70();
            continue;
        }
        sub_0c89c70();
        auto& w=js->field_0180[index];
        if (job.field_00 && w.field_90!=bool(job.field_38&16) && changeFiber(entry)) continue;
        index=sub_0c89bd0();
        js->field_0a80[index]=__rdtsc();
        if (entry.fiber) {
            sub_0c89c90("");
            sub_0c89bd0();
            fiberMask(w.field_90)[w.field_88/64] &= ~bit(w.field_88);
            resetWorker(w,true);
            sub_0c89bd0();
            SwitchToFiber(entry.fiber);
            sub_0c89bd0();
            sub_0c89cb0();
            continue;
        }
        auto* completion=(Unk_JobHandle*)job.field_10[0];
        if (job.field_00) {
            __builtin_memcpy(&w,&entry,0x70);
            w.field_80=-1;
            if (job.field_38&0x200) w.field_40=bit(index);
            job.field_00(job.field_08);
            finishJob();
        }
        if (completion) {
            sub_0c89c50("ExecuteJob - Dec Ctr");
            I64 value=__atomic_sub_fetch(&completion->field_20,1,__ATOMIC_SEQ_CST);
            sub_0c875f0(completion,value);
            sub_0c89c70();
        }
    }
}


// @func 0x00c89380
void sub_0c89380(Unk_JobHandle* counter, I64 target, U32 mode)
{
    sub_0c89c90("");
    sub_0c89bd0();
    U64 index=sub_0c89bd0();
    auto* js=g_1aa4780;
    auto& w=js->field_0180[index];
    auto* fiber=(w.field_90 ? js->field_4dc8 : js->field_4dc0)+w.field_88;

    auto* stack=sub_0c7d330();
    Unk_AllocStack* snapshot=nullptr;
    if (stack && stack->m_allocatorStackSize) {
        snapshot=AllocateAllocStack();
        sub_0c7db30(snapshot,stack);
        stack->m_allocatorStackSize=0;
    }
    Unk_JobWorker saved=w;
    saved.field_68=(U64)fiber;
    Suspended entry={};
    __builtin_memcpy(&entry,&saved,0x70);
    resetWorker(w,true);
    sub_0c89c50("SuspendJob");
    if (!counter || sub_0c875d0(readValue((U64)counter),target,mode)) {
        clearWait(saved.field_00,0);
        clearWait(entry.job,0);
        schedule(entry);
    } else {
        entry.job.field_10[1]=(U64)counter;
        entry.job.field_10[3]=target;
        entry.job.field_38=(entry.job.field_38&~U64(3))|(mode&3);
        block(entry);
    }
    sub_0c89c70();
    auto* next=sub_0c87b00(0);
    if (!next) RECON_TRAP();
    sub_0c89bd0();
    SwitchToFiber(next);
    sub_0c89cb0();

    // A resumed fiber need not be running on the suspending worker.
    U64 resumed=sub_0c89bd0();
    __builtin_memcpy(&g_1aa4780->field_0180[resumed],&saved,0xd8);
    auto current=GetCurrentFiber();
    sub_0c82010((U64)fiber);
    sub_0c82010((U64)&current);
    sub_0c89bd0();
    if (snapshot) {
        auto* dest=sub_0c7d330();
        if (dest) {
            sub_0c7db30(dest,snapshot);
            sub_0c7db60(snapshot);
            FreeThreadAllocStack();
            sub_0c7db60(dest);
        }
    }
}
