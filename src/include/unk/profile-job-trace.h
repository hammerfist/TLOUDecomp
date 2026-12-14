#pragma once
#include "unk/profile-queries.h"
#include "unk/msg.h"
#include "../../shared/corelib/job/job-system.h"
void* operator new(size_t,void*);
void sub_0a85ce0(ProfileQueryName*,int,const char*);
namespace Trace1223 {
using Entry=Unk_JobTraceEntry;
using Marker=Unk_ProfileMarker;
struct Range { U64 start,end,cutoff; };
struct JobSample {
    Entry* first;
    Entry* last;
    U64 key;
    I32 priority;
    U32 pad;
    U64 start,end,target;
    I32 category;
    U32 counters[4];
    void clear() {
        first=last=nullptr;
        key=start=0;
        end=target=~U64(0);
        priority=category=-1;
    }
    void perf(Entry* e) {
        counters[0]=U32(e->field_10);
        counters[1]=U32(e->field_10>>32);
        counters[2]=U32(e->field_18);
        counters[3]=U32(e->field_18>>32);
    }
    bool ready() const { return first && end!=~U64(0); }
};
static_assert(sizeof(JobSample)==0x50,"job sample stride");
struct Search { U64 id,timestamp; };
using TraceFn=bool(*)(Entry*,int,void*);
using JobFn=bool(*)(JobSample*,int,void*);
using MarkerFn=bool(*)(Marker*,int,void*);
template<typename T> struct Ring {
    T* base;
    U64 capacity,count,head;
    T* latest() const { return base && count ? base+(head ? head : count)-1 : nullptr; }
    T* previous(T* e) const {
        if (!e || (count==capacity && e==base+head)) return nullptr;
        return e==base ? (count==capacity ? base+count-1 : nullptr) : e-1;
    }
    T* next(T* e) const {
        if (!e || e==latest()) return nullptr;
        return e+1==base+count ? base : e+1;
    }
};
inline Ring<Entry> trace(int i) {
    auto t=sub_0c6c010(i);
    if (!t) return {};
    return {t->field_00,t->field_08,t->field_10,t->field_18};
}
inline Ring<Marker> markers(int i) {
    auto p=((Unk_ProfileMgr*)sub_0a81b60())->m_158[6+i];
    return {p->m_00,p->m_08,p->m_10,p->m_18};
}
inline bool starts(Entry* e) { return e->field_08==15 || e->field_08==21; }
inline bool ends(Entry* e) { return e->field_08==16 || e->field_08==20; }
inline Unk_JobNameRecord* descriptor(Entry* e) {
    return sub_0c695a0((void(*)(U64))e->field_10);
}
inline void clearRows(Unk_ProfileMgr* mgr) {
    for (unsigned i=0;i<3;++i)
        __builtin_memset(*(void**)((U8*)mgr+0x28+8*i),0,12);
}
inline void clearSample(Unk_ProfileMgr* mgr) {
    U8* p=(U8*)mgr;
    *(Unk_JobNameRecord**)(p+0x250)=nullptr;
    ((JobSample*)(p+0x258))->clear();
    *(U64*)(p+0x2a8)=0;
    p[0x2b0]=255;
}
inline Marker* firstMarker(int i,const Range* range,U64* status) {
    auto ring=markers(i);
    auto e=ring.latest();
    while (e && e->m_start>range->start) {
        auto recent=e;
        e=ring.previous(e);
        if (range->cutoff!=~U64(0) && e && e->m_start<range->cutoff) {
            while (e && e->m_start>range->start) e=ring.previous(e);
            if (!e) { *status|=2; return recent; }
            return e;
        }
    }
    if (!e) *status|=4;
    return e;
}
inline Marker* nextMarker(int i,Marker* e,const Range* range) {
    auto ring=markers(i);
    do e=ring.next(e); while (e && e->m_end<range->start);
    return e && e->m_start<=range->end ? e : nullptr;
}
}
