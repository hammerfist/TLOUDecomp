// TU 1227, 0xa852d0..0xa858ff (18 functions), reconstructed by pending7. Path unresolved.
#include "unk/nd-tu-statics.h"
// @func 0x00a852d0 sym=_ZL11sub_0a852d0PcmPKcz
// @func 0x00a85390 sym=_ZL11sub_0a85390PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a852d0, sub_0a85390)

#include "unk/profile-queries.h"
using Ring=ProfileComputeRing;
using Event=Unk_ProfileEvent78;
static void** computeQueries(Event* event) { return (void**)event->pad_00; }

// @func 0x00a854b0
void sub_0a854b0(void* p,uint32_t id,const char* name) {
    auto entry=(ProfileQueryName*)p;
    entry->name=name;
    entry->category=sub_0a82870(sub_0a81b60(),id);
}

// @func 0x00a854e0
void sub_0a854e0(Ring* r) { *r={}; }

// @func 0x00a854f0
void sub_0a854f0(Ring* r,uint64_t count,Event* events) {
    *r={events,count,0,0};
    memset(events,0,sizeof(Event)*count);
    auto device=(Unk_GfxDevice*)sub_0b3a610();
    for (uint64_t i=0;i<r->capacity;++i) {
        Event* e=r->base+i;
        initProfilePair(device,computeQueries(e),i,"cmp-profile-query-start-%d","cmp-profile-query-end-%d");
        e->m_50[1]=0;
    }
}

// @func 0x00a85620
void sub_0a85620(Ring* r) { r->count=r->next=0; }

// @func 0x00a85630
Event* sub_0a85630(void* p) {
    auto r=(Ring*)p;
    if (!r->base) return nullptr;
    Event* entry=r->base+r->next;
    r->next=(r->next+1)%r->capacity;
    if (r->count<r->capacity) ++r->count;
    return entry;
}

// @func 0x00a85670
uint64_t sub_0a85670(Ring* r) { return r->count; }

// @func 0x00a85680
Event* sub_0a85680(Ring* r) {
    if (!r->count) return nullptr;
    return r->count<r->capacity?r->base:r->base+r->next;
}

// @func 0x00a856a0
Event* sub_0a856a0(Ring* r) {
    if (!r->count) return nullptr;
    return &r->base[(r->next?r->next:r->count)-1];
}

// @func 0x00a856d0
Event* sub_0a856d0(Ring* r,Event* entry) {
    const auto index = entry - r->base;
    if (r->count == r->capacity) {
        if (uint64_t(index) == r->next) return nullptr;
        return r->base + (index > 0 ? index - 1 : index - 1 + r->count);
    }
    return index > 0 ? r->base + (index - 1) : nullptr;
}

// @func 0x00a85730
Event* sub_0a85730(Ring* r,Event* entry) {
    const uint64_t index = entry - r->base;
    if (r->count == r->capacity) {
        const uint64_t last = (r->next ? r->next : r->count) - 1;
        if (index == last) return nullptr;
        return r->base + (index + 1 < r->count ? index + 1 : index + 1 - r->count);
    }
    return index + 1 < r->count ? r->base + (index + 1) : nullptr;
}

// @func 0x00a85800
void sub_0a85800(Event* e) {
    e->m_10[0]=uint64_t(sub_0b2d230((void**)computeQueries(e)[0]));
    e->m_10[1]=uint64_t(sub_0b2d230((void**)computeQueries(e)[1]));
}

// @func 0x00a857a0
void sub_0a857a0(Ring* r) {
    for (uint64_t i=0;i<r->count;++i) sub_0a85800(r->base+i);
}

// @func 0x00a85830
int sub_0a85830(Event* e,const char* name) { return strcpy_s((char*)&e->m_2c,32,name); }

// @func 0x00a85850
void sub_0a85850(Event** out,void** queue,ProfileQueryName* label) {
    *out=sub_0a82230(sub_0a81b60());
    if (queue && *out) {
        (*out)->m_60=uint64_t(label);
        sub_0b2d1f0(queue,computeQueries(*out)[0]);
        (*out)->m_50[1]=*(uint64_t*)sub_09b1f00();
    }
}

// @func 0x00a858b0
void sub_0a858b0(Event** event,void** queue) {
    if (queue && *event) sub_0b2d1f0(queue,computeQueries(*event)[1]);
}

// @func 0x00a858d0
void sub_0a858d0(Event** event,void** queue) {
    if (*event) ((uint8_t*)&(*event)->m_20)[1]=queue?sub_0b2d5d0(queue):0;
}
