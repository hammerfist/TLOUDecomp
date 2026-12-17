// TU 1229, 0xa85b00..0xa863ad (11 functions), reconstructed by pending7. Path unresolved.
#include "unk/nd-tu-statics.h"
// @func 0x00a85b00 sym=_ZL11sub_0a85b00PcmPKcz
// @func 0x00a85bc0 sym=_ZL11sub_0a85bc0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a85b00, sub_0a85bc0)

#include "unk/profile-queries.h"
using Pair=ProfileQueryPair;
using List=ProfileQueryList;
using Context=Unk_GfxContext;

// @func 0x00a85ce0
void sub_0a85ce0(ProfileQueryName* p,int id,const char* name) {
    p->name=name;
    p->category=sub_0a82840(sub_0a81b60(),id);
}

// @func 0x00a85d10
void sub_0a85d10(List* list,uint32_t capacity,Pair* storage) {
    // Q14: fields stored one by one, capacity first, in the original's store order.
    list->capacity=capacity;
    list->base=storage;
    list->next=storage;
    list->end=storage+capacity;
    memset(storage,0,capacity*sizeof(Pair));
    auto device=(Unk_GfxDevice*)sub_0b3a610();
    for (uint32_t i=0;i<list->capacity;++i) {
        Pair& p=list->base[i];
        initProfilePair(device,&p.start,i,"gpu-profile-query-start-%d","gpu-profile-query-end-%d");
        p.frame=0;
    }
}

// @func 0x00a85e50
void sub_0a85e50(List* list) {
    list->next=list->base;
    list->end=list->base+list->capacity;
}

// @func 0x00a85e70
void sub_0a85e70(List* list) {
    for (uint32_t i=0;i<list->capacity;++i) {
        // The list is re-read after each call, as the original does.
        sub_0b2d8b0(&list->base[i].start);
        sub_0b2d8b0(&list->base[i].end);
        list->base[i].frame=0;
    }
}

// @func 0x00a85ed0
void sub_0a85ed0(Pair* pair,Context* ctx) {
    pair->startTime=sub_0b32ab0(ctx,(uint64_t*)pair->start);
    pair->endTime=sub_0b32ab0(ctx,(uint64_t*)pair->end);
}

// @func 0x00a85f10
void sub_0a85f10(List* list,Context* ctx) {
    for (Pair* p=list->base;p<list->next;++p) sub_0a85ed0(p,ctx);
}
struct GpuSummary {
    uint32_t pad;
    float total;
    uint32_t samples;
    struct Category {
        float history[16];
        uint32_t cursor;
        float average,time;
        uint32_t count,extra;
        float ratio;
    } categories[128];
};

// @func 0x00a85f70
void sub_0a85f70(List* list,GpuSummary* out,Context* ctx,double scale) {
    uint64_t begin=sub_0b32ab0(ctx,(uint64_t*)list->base->start);
    uint64_t end=sub_0b32ab0(ctx,(uint64_t*)list->base->end);
    out->total=float(end-begin)*scale;
    out->samples=1;
    struct Interval { double start,end; uint32_t lo,hi; } intervals[128]={};
    for (int i=0;i<int(sub_0a827f0(sub_0a81b60()));++i) {
        auto& c=out->categories[i];
        c.time=0; c.count=c.extra=0;
    }
    for (Pair* p=list->base;p<list->next;++p) {
        p->complete=true;
        sub_0a85ed0(p,ctx);
        int i=p->label->category->m_category;
        if (i<0) continue;
        double a=p->startTime*scale,b=p->endTime*scale;
        if (a>b) {
            sub_0c84610(2);
            const auto cat=sub_0a82840(sub_0a81b60(),i);
            sub_0c84640("ERROR: the GPU profiling of \"%s\" in \"%s\" never ended!\n",cat->m_pName,p->label->name);
            b=a;
        }
        auto& c=out->categories[i];
        auto& last=intervals[i];
        ++c.count;
        if (last.start>0 && last.end>=a) {
            if (b>last.end) { c.time+=b-last.end; last.end=b; }
        } else {
            last.start=a;
            last.end=b;
            c.time+=b-a;
            c.extra+=last.hi-last.lo;
        }
    }
    for (int i=0;i<int(sub_0a827f0(sub_0a81b60()));++i) {
        auto& c=out->categories[i];
        c.ratio=c.time/16.666666f;
        c.history[c.cursor++&15]=c.time;
        uint32_t start=c.cursor<16?0:c.cursor-16;
        float sum=0;
        for (uint32_t j=start;j<c.cursor;++j) sum+=c.history[j&15];
        c.average=sum*(1.f/float(c.cursor-start));
    }
}

// @func 0x00a86300
void sub_0a86300(Pair** out,Context* ctx,ProfileQueryName* label) {
    Pair* p=(Pair*)sub_0a82200(sub_0a81b60());
    *out=p;
    // The label store and the flag test use the new pair; after each call it is read back from *out.
    if (ctx && p) {
        p->label=label;
        if (!p->complete) {
            sub_0b32ab0(ctx,(uint64_t*)p->start);
            sub_0b32ab0(ctx,(uint64_t*)(*out)->end);
        }
        EndQuery(ctx,(*out)->start);
        (*out)->startTime=(*out)->endTime=0;
        (*out)->complete=false;
        (*out)->frame=sub_0b3a650();
    }
}

// @func 0x00a86390
void sub_0a86390(Pair** out,Context* ctx) {
    if (ctx && *out) EndQuery(ctx,(*out)->end);
}
