// TU 1126, ndlib/anim. Reconstruction by pending5. Names and types inferred unless noted.
#include "unk/nd-tu-statics.h"

// @func 0x00a0c0c0 sym=_ZL11sub_0a0c0c0PcmPKcz


// @func 0x00a0c180 sym=_ZL11sub_0a0c180PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a0c0c0, sub_0a0c180)
#include "unk/cutscene.h"
#include "unk/corelib-memory.h"

void sub_0c84640(const char*,...);
void* sub_0c810b0(size_t,U32);
// Effect variant layout shared with TU1089.
struct Unk_EffTag {
    uint32_t id;
    union { int32_t i; float f; uint32_t u; } value;
};
struct Unk_EffTagTable {
    U32 id;
    float frame;
    U32 count;
    Unk_EffTag* tags;
};
struct Unk_EffTrack {
    U32 id;
    I32 count;
    Unk_EffTagTable* items;
};
struct Unk_EffEntry {
    U32 track;
    const Unk_EffTagTable* data;
    U64 field_10;
    bool a,b;
};
static_assert(sizeof(Unk_EffEntry)==32 && sizeof(Unk_EffTagTable)==24,"effect strides");
void sub_09d45f0(Unk_EffTag*);
U32 sub_09d4600(void*);
float sub_09d4630(const void*);
U32 sub_09d4640(const void*);
void sub_09d4650(Unk_EffTag*,U32,const char*);


// @func 0x00a0c2a0
U32 sub_0a0c2a0(const void* p) { return ((const Unk_EffTagTable*)p)->id; }

// @func 0x00a0c2b0
float sub_0a0c2b0(const void* p) { return ((const Unk_EffTagTable*)p)->frame; }
static inline Unk_EffTag* findTag(const Unk_EffTagTable* table,U32 id)
{
    // The tag pointer is read once and stepped; the index is 64-bit [V 0xa0c2d4, 0xa0c2f3].
    Unk_EffTag* tag=table->tags;
    for (U64 i=0;i<table->count;++i,++tag)
        if (sub_09d4600(tag)==id) return tag;
    return nullptr;
}

// @func 0x00a0c2c0
float sub_0a0c2c0(const Unk_EffTagTable* p)
{
    auto* tag=findTag(p,0xaf738bf4);
    return tag ? sub_09d4630(tag) : -5000.0f;
}

// @func 0x00a0c330
const void* sub_0a0c330(const void* table,U32 id)
{
    return findTag((const Unk_EffTagTable*)table,id);
}

// @func 0x00a0c3a0
bool sub_0a0c3a0(const Unk_EffTagTable* p) { return findTag(p,0xaf738bf4)!=nullptr; }

// @func 0x00a0c410
U32 sub_0a0c410(void* p) { return ((Unk_EffTagTable*)p)->count; }

// @func 0x00a0c420
void* sub_0a0c420(void* p,U32 i)
{
    auto* table=(Unk_EffTagTable*)p;
    return i<table->count ? table->tags+i : nullptr;
}

// @func 0x00a0c440
bool sub_0a0c440(Unk_EffTagTable* dst,const Unk_EffTagTable* src,U32 id,U32 nModify,
                        const U32* keys,const U64* values,I32 nAdd,const U32* addKeys,
                        const U64* addValues,const Unk_AllocContext* context,bool fresh)
{
    dst->id=id ? id : src->id;
    dst->frame=src->frame;
    I32 old=fresh ? 0 : src->count;
    I32 n=old+nAdd;
    Unk_AllocContext ctx=*context;
    auto* tags=(Unk_EffTag*)sub_0c812c0(n<0 ? ~0ull : size_t(n)*8,&ctx,16);
    // The original checks allocation only after the initialization loop.
    for (I32 i=0;i<n;++i) sub_09d45f0(tags+i);
    if (!tags) return false;
    I32 count=0;
    for (I32 i=0;i<old;++i) {
        I32 j=0;
        for (;j<I32(nModify);++j)
            if (sub_09d4600(src->tags+i)==keys[j]) break;
        if (j>=I32(nModify)) tags[count++]=src->tags[i];
        else if (values[j]) sub_09d4650(tags+count++,keys[j],(const char*)values[j]);
    }
    for (I32 i=0;i<nAdd;++i) sub_09d4650(tags+count++,addKeys[i],(const char*)addValues[i]);
    dst->count=count;
    dst->tags=tags;
    return true;
}
static inline void addEffect(Unk_Tu1126Array* list,const Unk_EffTagTable* item,U32 id,bool a,bool b)
{
    if (list->m_count<list->m_capacity) {
        auto& dst=((Unk_EffEntry*)list->m_data)[list->m_count];
        dst.track=id;
        dst.data=item;
        dst.a=a;
        dst.b=b;
        ++list->m_count;
    } else {
        sub_0c84610(3);
        sub_0c84640(" !!! Anim '%s' has too many effects for the effect list !!!\n","");
    }
}

// @func 0x00a0ca60
void sub_0a0ca60(Unk_Tu1126Array* list,const Unk_EffTagTable* item,U32 id,bool a,bool b)
{
    addEffect(list,item,id,a,b);
}

// @func 0x00a0c670
void sub_0a0c670(const Unk_EffTrack* track,bool loop,bool a,bool b,bool forward,
                         Unk_Tu1126Array* list,float start,float end,float last)
{
    if (!track || start==end || !list) return;
    I32 count=track->count;
    for (I32 i=0;i<count;++i) {
        auto& item=track->items[i];
        float f=item.frame,stop=-5000;
        if (item.count) {
            auto* duration=findTag(&item,0xaf738bf4);
            stop=(duration ? sub_09d4630(duration) : -5000.0f)+1e-6f;
            if (auto* direction=findTag(&item,0x16dae5ec)) {
                U32 which=sub_09d4640(direction);
                if (which==(forward ? 0xbdabfb55 : 0x3dcb81c5)) continue;
            }
        }
        bool active;
        if (forward) {
            if (f<0) {
                if (f==-1) f=last;
            } else if (f==0) f=1e-6f;
            active=(!loop && start==0 && f==0) || (start<f && f<=end)
                   || (f<=end && stop>0 && stop>=end);
        } else {
            if (f<0) {
                if (f==-1) f=last;
            } else if (f==last) f=last-1e-6f;
            active=(!loop && start==last && f==last) || (f>=end && start>f)
                   || (stop>=start && stop>0 && start>f);
        }
        if (active) addEffect(list,track->items+i,track->id,a,b);
    }
}

// @func 0x00a0cac0
void sub_0a0cac0(void* p,bool forward,bool loop,bool a,bool b,void* out,float start,float end,float last)
{
    auto* track=(Unk_EffTrack*)p;
    auto* list=(Unk_Tu1126Array*)out;
    if (forward && start>end) {
        sub_0a0c670(track,loop,a,b,true,list,0,end,last);
        end=last;
    } else if (!forward && end>start) {
        sub_0a0c670(track,loop,a,b,false,list,start,0,last);
        start=last;
    }
    sub_0a0c670(track,loop,a,b,forward,list,start,end,last);
}

// @func 0x00a0cba0
const Unk_EffTagTable* sub_0a0cba0(const Unk_EffTrack* p,U32 id)
{
    for (I32 i=0;i<p->count;++i)
        if (p->items[i].id==id) return p->items+i;
    return nullptr;
}

// @func 0x00a0cbe0
void sub_0a0cbe0(Unk_Tu1126Array* p)
{
    p->m_data=nullptr;
    p->m_capacity=p->m_count=0;
}

// @func 0x00a0cbf0
void sub_0a0cbf0(Unk_Tu1126Array* p,U32 capacity)
{
    p->m_capacity=capacity;
    p->m_data=capacity ? (U8*)sub_0c810b0(size_t(capacity)*32,16) : nullptr;
    p->m_count=p->m_10=p->m_14=0;
}

// @func 0x00a0cc40
void sub_0a0cc40(Unk_Tu1126Array* p,I64 delta,uintptr_t lo,uintptr_t hi)
{
    char* q=(char*)p->m_data;
    if (q<(char*)hi && q>=(char*)lo && q) p->m_data=(U8*)(q+delta);
}

// @func 0x00a0cc60
void sub_0a0cc60(Unk_Tu1126Array* p,U32 i)
{
    if (i>=p->m_count) return;
    auto* entries=(Unk_EffEntry*)p->m_data;
    for (;i<p->m_count-1;++i) {
        entries[i].track=entries[i+1].track;
        entries[i].a=entries[i+1].a;
        entries[i].b=entries[i+1].b;
        entries[i].data=entries[i+1].data;
        entries[i].field_10=entries[i+1].field_10;
    }
    --p->m_count;
}

// @func 0x00a0ccb0
void sub_0a0ccb0(Unk_Tu1126Array* p,U32 i)
{
    if (i<p->m_count) ((Unk_EffEntry*)p->m_data)[i].a^=1;
}

// @func 0x00a0ccd0
void* sub_0a0ccd0(void* p,U32 i) { return ((Unk_Tu1126Array*)p)->m_data+size_t(i)*32; }
