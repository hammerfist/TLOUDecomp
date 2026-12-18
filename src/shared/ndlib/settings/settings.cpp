// TU 1377, 0xbc9d50..0xbce6da (87 functions), reconstructed by pending7. c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/settings/settings.cpp
#include "unk/nd-tu-statics.h"
// @func 0x00bc9d50 sym=_ZL11sub_0bc9d50PcmPKcz
// @func 0x00bc9e10 sym=_ZL11sub_0bc9e10PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0bc9d50, sub_0bc9e10)

#include "unk/nd-settings-control.h"
#include <string.h>
#include <xmmintrin.h>

#define SETTINGS_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/settings/settings.cpp"
using Control=Unk_SettingsControl;
using Setting=Unk_Setting1377;
using Link=Unk_SettingLink;
using Hash=Unk_SettingHash;
using Blend=SettingBlend1377;
static constexpr U32 defaultId=0x309861e2;
static Process* resolve(const Setting* key) {
    if (!key->handle || !key->processId) return nullptr;
    Process* p=key->handle->m_pProcess;
    if (!p || p->field_8c!=key->processId) return nullptr;
    if (g_177157b|g_177157c) CheckProcessAccessConflict(p);
    if (g_177157d) RecordProcessAccess(p,"",0,"");
    return p;
}
static void setKey(Setting* s,U32 id,void* addr,Process* owner) {
    s->handle=owner?owner->m_pHandle:nullptr;
    s->processId=owner?owner->field_8c:0;
    s->addr=addr;
    s->name=id;
    s->expiry=0;
}

// @func 0x00bce280
bool sub_0bce280(void*,const Setting* a,const Setting* b) {
    if (a->addr!=b->addr || a->name!=b->name) return false;
    Process* left=resolve(a);
    return left==resolve(b);
}
static U32 hashIndex(Hash* h,const Setting* s) {
    return U32(uintptr_t(s->addr))%h->count;
}
static Link* findLink(Hash* h,const Setting* key) {
    for (Link* n=h->heads[hashIndex(h,key)];n;n=n->next)
        if (sub_0bce280(nullptr,n->key,key)) return n;
    return h->heads[h->count];
}
static Setting* findSetting(Control* c,U32 id,void* addr,void* owner) {
    Setting key={};
    setKey(&key,id,addr,(Process*)owner);
    Link* n=findLink(&c->hash,&key);
    return n==c->hash.heads[c->hash.count]?nullptr:n->value;
}

// @func 0x00bce3a0
Link* sub_0bce3a0(Hash* h,Setting* key,Setting** value,int mode) {
    Link* n=findLink(h,key);
    Link*& head=h->heads[hashIndex(h,key)];
    if (n!=h->heads[h->count]) {
        if (mode!=1) { n->key=key; n->value=*value; }
        return n;
    }
    RECON_ASSERTF(h->dead,"m_pDeadList != NULL",".\\corelib/containers/hashtable.h","Insert",436,"Hash table overflow");
    n=h->dead;
    h->dead=n->next;
    n->key=key; n->value=*value;
    if (n!=h->heads[h->count]) {
        n->prev=nullptr;
        n->next=head;
        if (head) head->prev=n;
        head=n;
    }
    return n;
}
static U32 hashBytes(U32 n) { return (((n+15)&~15u)*8+16)+(n+1)*32; }

// @func 0x00bce550
void sub_0bce550(Hash* h,int n,const char* file,U32 line,const char* func) {
    h->ready=false;
    U32 count=(n+15)&~15u;
    U8* block=(U8*)sub_0c7d290(hashBytes(n),16,file,line,func);
    h->heads=h->array=(Link**)block;
    h->limit=h->heads+count;
    h->count=count;
    h->capacity=n;
    h->stride=sizeof(Link);
    h->dead=h->begin=(Link*)(block+count*8+16);
    h->end=h->begin+n;
    h->heads[count]=h->end;
    h->end->prev=h->end->next=h->end;
    for (int i=0;i<n;++i) {
        h->begin[i].next=h->begin+i+1;
        h->begin[i].prev=i?h->begin+i-1:nullptr;
    }
    h->begin[n-1].next=nullptr;
    memset(h->heads,0,count*8);
    h->ready=true;
}

// @func 0x00bce690
void sub_0bce690() {
    Control& c=g_1a7f8a0;
    memset(c.live,0,sizeof c.live);
    c.hash.count=0;
    c.hash.ready=false;
    c.hash.heads=nullptr;
    c.hash.dead=nullptr;
    g_1a85e40=9;
}

// @func 0x00bcc9c0
void sub_0bcc9c0(Control* c) {
    U32 size=sub_0c7d010(110);
    U32 n=size/4000-16;
    while (2400*n+hashBytes(n*25)<size) ++n;
    c->max=n-1;
    RECON_ASSERT(c->max<=8192,"m_maxNumSettings <= kMaxSettings",SETTINGS_FILE,"Init",329);
    Unk_AllocContext ctx={5};
    c->memory=sub_0c811e0(size,&ctx);
    alignas(16) U8 buffer[256];
    auto allocator=(Unk_Allocator*)buffer;
    sub_0c7e9d0(allocator,nullptr);
    sub_0c7ec20(allocator,c->memory,size);
    PushAllocator(allocator,"",0,"");
    for (int i=0;i<25;++i) {
        c->settings[i]=new Setting[c->max];
        memset(c->settings[i],0,c->max*sizeof(Setting));
        memset(c->live[i],0,sizeof c->live[i]);
    }
    sub_0bce550(&c->hash,c->max*25,"",0,"");
    PopAllocator();
    sub_0c7ea10(allocator);
    c->used=0;
    c->serial=1;
    c->clearTimed=false;
    c->highWater=0;
    c->field_6540=0;
}

// @func 0x00bcc9b0
void sub_0bcc9b0() { sub_0bcc9c0(&g_1a7f8a0); }
static int bucketIndex(Control* c,int priority) {
    for (U32 i=0;i<c->used;++i) if (c->priorities[i]==priority) return i;
    return -1;
}

// @func 0x00bcded0
void FreeSetting(Control* c,Setting* s) {
    int bucket=bucketIndex(c,s->priority);
    RECON_ASSERT(bucket!=-1,"bucket != -1",SETTINGS_FILE,"FreeSetting",180);
    auto slot=s-c->settings[bucket];
    Hash* h=&c->hash;
    Link* n=findLink(h,s);
    RECON_ASSERT(slot<c->max,"iSlotIndex < m_maxNumSettings",SETTINGS_FILE,"FreeSetting",185);
    RECON_ASSERT(n!=h->heads[h->count],"htIt != m_settingHashTable.End()",SETTINGS_FILE,"FreeSetting",186);
    if (n->prev) n->prev->next=n->next;
    if (n->next) n->next->prev=n->prev;
    Link*& head=h->heads[hashIndex(h,s)];
    if (head==n) head=n->next;
    n->next=h->dead;
    h->dead=n;
    c->live[bucket][slot/64]&=~(U64(1)<<(slot%64));
    s->flags&=~1;
    s->serial=0;
}

// @func 0x00bce130
Setting* sub_0bce130(Control* c,U32 bucket) {
    U64* bits=c->live[bucket];
    U32 i=0;
    while (i<128 && !~bits[i]) ++i;
    U32 slot=i==128?~0u:i*64+__builtin_ctzll(~bits[i]);
    RECON_ASSERTF(slot<c->max,"iSlotIndex < m_maxNumSettings",SETTINGS_FILE,"AllocSetting",155,
                  "Ran out of settings! index %d max %d",slot,c->max);
    bits[slot/64]|=U64(1)<<(slot%64);
    Setting* s=c->settings[bucket]+slot;
    bool defer=((U8*)&g_1769bb0)[0x18] && ((U8*)&g_1524a70)[0xd8];
    s->flags=(s->flags&~32)|(defer?32:0);
    return s;
}
static void setRecord(Setting* s,U32 id,void* addr,const void* src,U32 size,Blend fn,
                      Process* owner,U32 priority,float t) {
    s->flags=(s->flags&0xe0)|1;
    setKey(s,id,addr,owner);
    s->priority=priority;
    s->size=size;
    s->apply=fn;
    s->blend=t;
    memcpy(s->data,src,size);
    s->value=s->data;
}

// @func 0x00bcdb10
Setting* sub_0bcdb10(Control* c,U32 id,void* addr,const void* src,U32 size,Blend fn,
                              void* owner,U32 priority,float t) {
    auto heap=(U8*)g_1769bb0.field_1c0;
    RECON_ASSERT(!heap || uintptr_t(addr)<*(uintptr_t*)(heap+0xa0) || uintptr_t(addr)>=*(uintptr_t*)(heap+0xa8),
                 "!g_processMgr.GetHeap()->IsPointerInHeap(value)",SETTINGS_FILE,"NewSetting",252);
    Setting* s=findSetting(c,id,addr,owner);
    bool replaced=s && s->priority!=I32(priority);
    if (replaced) { FreeSetting(c,s); s=nullptr; }
    if (!s) {
        int i=bucketIndex(c,priority);
        if (i<0) {
            RECON_ASSERT(c->used<25,"m_numUsedBuckets < kMaxSettingsBuckets",SETTINGS_FILE,"NewSetting",280);
            i=c->used++;
            c->priorities[i]=priority;
        }
        s=sub_0bce130(c,i);
        if (!s) {
            sub_0c84610(6);
            sub_0c84a70("Ran out of SettingsControl settings!!!\n");
            return nullptr;
        }
        s->serial=c->serial++;
        if (replaced) s->flags&=~32;
    }
    setRecord(s,id,addr,src,size,fn,(Process*)owner,priority,t);
    RECON_ASSERT(size<=32,"valueSize <= sizeof(pSetting->m_data)",SETTINGS_FILE,"SetSetting",234);
    sub_0bce3a0(&c->hash,s,&s,0);
    return s;
}


// @func 0x00bce540
static void sub_0bce540(void* out,const void* in,U32 n,float) { memcpy(out,in,n); }

// @func 0x00bc9fe0
static void sub_0bc9fe0(void* out,const void* in,U32,float) { *(U8*)out=*(const U8*)in; }

// @func 0x00bca0a0
static void sub_0bca0a0(void* out,const void* in,U32,float t) {
    I32& value=*(I32*)out;
    // Q14: Convert both endpoints before computing the weights.
    float a=value;
    float b=*(const I32*)in;
    value=I32((1-t)*a+t*b+.5f);
}

// @func 0x00bca180
static void sub_0bca180(void* out,const void* in,U32,float) { memcpy(out,in,4); }

// @func 0x00bca240
static void sub_0bca240(void* out,const void* in,U32,float t) {
    float& value=*(float*)out;
    value=(1-t)*value+t*(*(const float*)in);
}

// @func 0x00bca310
static void sub_0bca310(void* out,const void* in,U32,float t) {
    struct Value { U8 flag; int first,second; float factor; };
    auto& dst=*(Value*)out;
    auto& src=*(const Value*)in;
    if (t==1) {
        dst.flag=src.flag;
        dst.first=src.first;
        dst.second=src.second;
        dst.factor=src.factor;
    } else if (t!=0) {
        dst.second=src.first;
        dst.factor=t;
    }
}

// @func 0x00bca9d0
static void sub_0bca9d0(void* out,const void* in,U32,float) { memcpy(out,in,16); }
static I32 currentFrame() { return *(I32*)((U8*)g_1524a70.field_18+0xa0); }
static void addProcess(void* addr,const void* src,U32 size,Blend fn,U32 priority,void* owner,float t) {
    RECON_ASSERT(priority<=32000,"inPriority <= kMaxSettingPriority",SETTINGS_FILE,"AddProcessSetting",414);
    if (owner)
        if (Setting* s=sub_0bcdb10(&g_1a7f8a0,0,addr,src,size,fn,owner,priority+1,t)) s->flags|=2;
}
static void addTimed(U32 id,void* addr,const void* src,U32 size,Blend fn,U32 priority,I32 duration,float t) {
    duration+=g_1a85e40;
    RECON_ASSERT(priority<=32000,"inPriority <= kMaxSettingPriority",SETTINGS_FILE,"AddTimedSetting",435);
    if (Setting* s=sub_0bcdb10(&g_1a7f8a0,id,addr,src,size,fn,nullptr,priority+1,t)) {
        s->flags|=4;
        s->expiry=duration+currentFrame();
    }
}
static void removeKey(U32 id,void* addr,void* owner) {
    if (Setting* s=findSetting(&g_1a7f8a0,id,addr,owner)) FreeSetting(&g_1a7f8a0,s);
}
static void setDefault(void* addr,const void* src,U32 size,bool external) {
    if (Setting* s=sub_0bcdb10(&g_1a7f8a0,defaultId,addr,src,size,sub_0bce540,nullptr,0,1)) {
        s->flags|=8;
        if (external) { s->flags|=16; s->value=src; }
    }
}
static void copyDefault(void* out,void* addr) {
    if (Setting* s=findSetting(&g_1a7f8a0,defaultId,addr,nullptr)) s->apply(out,s->value,s->size,1);
}

// @func 0x00bc9f30
void sub_0bc9f30(U8* addr,const U8* src,U32 priority,void* owner,float blend) {
    addProcess(addr,src,1,sub_0bc9fe0,priority,owner,blend);
}

// @func 0x00bc9ff0
void sub_0bc9ff0(void* addr,const void* src,U32 priority,void* owner,float blend) {
    addProcess(addr,src,4,sub_0bca0a0,priority,owner,blend);
}

// @func 0x00bca0d0
void sub_0bca0d0(I32* addr,const I32* src,U32 priority,void* owner,float blend) {
    addProcess(addr,src,4,sub_0bca180,priority,owner,blend);
}

// @func 0x00bca190
void sub_0bca190(float* addr,const float* src,U32 priority,void* owner,float blend) {
    addProcess(addr,src,4,sub_0bca240,priority,owner,blend);
}

// @func 0x00bca260
void sub_0bca260(void* addr,const void* src,U32 priority,void* owner,float blend) {
    addProcess(addr,src,16,sub_0bca310,priority,owner,blend);
}

// @func 0x00bca370
void sub_0bca370(U32* addr,const U32* src,U32 priority,void* owner,float blend) {
    addProcess(addr,src,4,sub_0bca180,priority,owner,blend);
}

// @func 0x00bca420
void sub_0bca420(U32 id,U8* addr,const U8* src,U32 priority,const I32* duration,float blend) {
    addTimed(id,addr,src,1,sub_0bc9fe0,priority,*duration,blend);
}

// @func 0x00bca4f0
void sub_0bca4f0(U32 id,I32* addr,const I32* src,U32 priority,const I32* duration,float blend) {
    addTimed(id,addr,src,4,sub_0bca0a0,priority,*duration,blend);
}

// @func 0x00bca5c0
void sub_0bca5c0(U32 id,I32* addr,const I32* src,U32 priority,const I32* duration,float blend) {
    addTimed(id,addr,src,4,sub_0bca180,priority,*duration,blend);
}

// @func 0x00bca690
void sub_0bca690(U32 id,float* addr,const float* src,U32 priority,const I32* duration,float blend) {
    addTimed(id,addr,src,4,sub_0bca240,priority,*duration,blend);
}

// @func 0x00bca760
void sub_0bca760(U32 id,void* addr,const void* src,U32 priority,const I32* duration,float blend) {
    addTimed(id,addr,src,16,sub_0bca310,priority,*duration,blend);
}

// @func 0x00bca830
void sub_0bca830(U32 id,U32* addr,const U32* src,U32 priority,const I32* duration,float blend) {
    addTimed(id,addr,src,4,sub_0bca180,priority,*duration,blend);
}

// @func 0x00bca900
void sub_0bca900(U32 id,__m128* addr,const __m128* src,I32 priority,const U32* duration,float blend) {
    addTimed(id,addr,src,16,sub_0bca9d0,priority,*duration,blend);
}

// @func 0x00bca9e0
void sub_0bca9e0(U8* addr,void* owner) {
    removeKey(0,addr,owner);
}

// @func 0x00bcaab0
void sub_0bcaab0(void* addr,void* owner) {
    removeKey(0,addr,owner);
}

// @func 0x00bcab80
void sub_0bcab80(void* addr,void* owner) {
    removeKey(0,addr,owner);
}

// @func 0x00bcac50
void sub_0bcac50(void* addr,void* owner) {
    removeKey(0,addr,owner);
}

// @func 0x00bcad20
void sub_0bcad20(void* addr,void* owner) {
    removeKey(0,addr,owner);
}

// @func 0x00bcadf0
void sub_0bcadf0(void* addr,void* owner) {
    removeKey(0,addr,owner);
}

// @func 0x00bcaec0
void sub_0bcaec0(void* addr,void* owner) {
    removeKey(0,addr,owner);
}

// @func 0x00bcaf90
void sub_0bcaf90(void* addr,void* owner) {
    removeKey(0,addr,owner);
}

// @func 0x00bcb060
void sub_0bcb060(void* addr,void* owner) {
    removeKey(0,addr,owner);
}

// @func 0x00bcb130
void sub_0bcb130(void* addr,void* owner) {
    removeKey(0,addr,owner);
}

// @func 0x00bcb200
void sub_0bcb200(U32 id,void* addr) {
    removeKey(id,addr,nullptr);
}

// @func 0x00bcb2c0
void sub_0bcb2c0(U32 id,I32* addr) {
    removeKey(id,addr,nullptr);
}

// @func 0x00bcb380
void sub_0bcb380(U32 id,I32* addr) {
    removeKey(id,addr,nullptr);
}

// @func 0x00bcb440
void sub_0bcb440(U32 id,float* addr) {
    removeKey(id,addr,nullptr);
}

// @func 0x00bcb500
void sub_0bcb500(U32 id,void* addr) {
    removeKey(id,addr,nullptr);
}

// @func 0x00bcb5c0
void sub_0bcb5c0(U32 id,__m128* addr) {
    removeKey(id,addr,nullptr);
}

// @func 0x00bcb680
void sub_0bcb680(U32 id,void* addr) {
    removeKey(id,addr,nullptr);
}

// @func 0x00bcb740
void sub_0bcb740(U32 id,void* addr) {
    removeKey(id,addr,nullptr);
}

// @func 0x00bcb800
void sub_0bcb800(U32 id,void* addr) {
    removeKey(id,addr,nullptr);
}

// @func 0x00bcb8c0
void sub_0bcb8c0(U32 id,U32* addr) {
    removeKey(id,addr,nullptr);
}

// @func 0x00bcb980
void sub_0bcb980(U8* addr,const U8* src) {
    setDefault(addr,src,1,false);
}

// @func 0x00bcb9e0
void sub_0bcb9e0(I32* addr,const I32* src) {
    setDefault(addr,src,4,false);
}

// @func 0x00bcba40
void sub_0bcba40(I32* addr,const I32* src) {
    setDefault(addr,src,4,false);
}

// @func 0x00bcbaa0
void sub_0bcbaa0(float* addr,const float* src) {
    setDefault(addr,src,4,false);
}

// @func 0x00bcbb00
void sub_0bcbb00(void* addr,const void* src) {
    setDefault(addr,src,16,false);
}

// @func 0x00bcbb60
void sub_0bcbb60(__m128* addr,const __m128* src) {
    setDefault(addr,src,16,false);
}

// @func 0x00bcbbc0
void sub_0bcbbc0(void* addr,const void* src) {
    setDefault(addr,src,16,false);
}

// @func 0x00bcbc20
void sub_0bcbc20(void* addr,const void* src) {
    setDefault(addr,src,32,false);
}

// @func 0x00bcbc80
void sub_0bcbc80(void* addr,const void* src) {
    setDefault(addr,src,16,false);
}

// @func 0x00bcbce0
void sub_0bcbce0(U32* addr,const U32* src) {
    setDefault(addr,src,4,false);
}

// @func 0x00bcbd40
void sub_0bcbd40(void* addr,const void* src) {
    setDefault(addr,src,1,true);
}

// @func 0x00bcbda0
void sub_0bcbda0(void* addr,const void* src) {
    setDefault(addr,src,4,true);
}

// @func 0x00bcbe00
void sub_0bcbe00(void* addr,const void* src) {
    setDefault(addr,src,4,true);
}

// @func 0x00bcbe60
void sub_0bcbe60(void* addr,const void* src) {
    setDefault(addr,src,4,true);
}

// @func 0x00bcbec0
void sub_0bcbec0(void* addr,const void* src) {
    setDefault(addr,src,16,true);
}

// @func 0x00bcbf20
void sub_0bcbf20(void* out,void* addr) {
    copyDefault(out,addr);
}

// @func 0x00bcbff0
void sub_0bcbff0(void* out,void* addr) {
    copyDefault(out,addr);
}

// @func 0x00bcc0c0
void sub_0bcc0c0(void* out,void* addr) {
    copyDefault(out,addr);
}

// @func 0x00bcc190
void sub_0bcc190(void* out,void* addr) {
    copyDefault(out,addr);
}

// @func 0x00bcc260
void sub_0bcc260(void* out,void* addr) {
    copyDefault(out,addr);
}

// @func 0x00bcc330
void sub_0bcc330(void* out,void* addr) {
    copyDefault(out,addr);
}

// @func 0x00bcc400
void sub_0bcc400(void* out,void* addr) {
    copyDefault(out,addr);
}

// @func 0x00bcc4d0
void sub_0bcc4d0(void* out,void* addr) {
    copyDefault(out,addr);
}

// @func 0x00bcc5a0
void sub_0bcc5a0(void* out,void* addr) {
    copyDefault(out,addr);
}

// @func 0x00bcc670
void sub_0bcc670(void* out,void* addr) {
    copyDefault(out,addr);
}

template<class F> static void visit(Control* c,U32 bucket,F fn) {
    for (U32 word=0;word<128 && word*64<c->max;++word) {
        U64 remaining=~U64(0);
        while (U64 bits=c->live[bucket][word]&remaining) {
            U32 bit=__builtin_ctzll(bits);
            U32 slot=word*64+bit;
            if (slot>=c->max) return;
            fn(c->settings[bucket]+slot);
            remaining=~((U64(1)<<bit)|((U64(1)<<bit)-1));
        }
    }
}

// @func 0x00bcc740
void sub_0bcc740() { g_1a7f8a0.clearTimed=true; }

// @func 0x00bcc770
void sub_0bcc770(Control* c,Process* owner) {
    for (U32 i=0;i<c->used;++i) visit(c,i,[&](Setting* s) {
        if (resolve(s)==owner) FreeSetting(c,s);
    });
}

// @func 0x00bcc750
void sub_0bcc750(Process* owner) { sub_0bcc770(&g_1a7f8a0,owner); }

// @func 0x00bcd1c0
void sub_0bcd1c0(Control* c,const I32* ticks) {
    for (U32 i=0;i<c->used;++i) visit(c,i,[&](Setting* s) {
        if (s->flags&4) s->expiry+=*ticks;
    });
}

// @func 0x00bcd1a0
void sub_0bcd1a0(const I32* delta) { sub_0bcd1c0(&g_1a7f8a0,delta); }

// @func 0x00bccc30
void sub_0bccc30(Control* c,bool keepExpired) {
    U32 order[25];
    for (U32 i=0;i<c->used;++i) order[i]=i;
    for (U32 i=0;i<c->used;++i) {
        for (U32 j=i+1;j<c->used;++j) {
            if (c->priorities[order[i]]>c->priorities[order[j]]) {
                U32 tmp=order[i]; order[i]=order[j]; order[j]=tmp;
            }
        }
    }
    int total=0;
    for (U32 i=0;i<c->used;++i) visit(c,order[i],[&](Setting* s) {
        ++total;
        if (s->flags&32) { s->flags&=~32; return; }
        if (s->flags&4) {
            Process* p=resolve(s);
            I32 frame=p?p->field_b0->m_frame:currentFrame();
            if ((frame>=s->expiry || (c->clearTimed && s->priority!=240)) && !keepExpired) {
                FreeSetting(c,s); return;
            }
        }
        if ((s->flags&2) && !resolve(s)) { FreeSetting(c,s); return; }
        s->apply(s->addr,s->value,s->size,s->blend);
    });
    if (total>c->highWater) c->highWater=total;
    c->clearTimed=false;
}

// @func 0x00bccc20
void sub_0bccc20(bool flag) { sub_0bccc30(&g_1a7f8a0,flag); }

template<class F> static bool floatFields(const Unk_FastFloatEntry* table,I32 count,F fn) {
    struct Field { U64 pad; I32 offset; };
    struct Fields { Field** fields; U32 count; };
    struct Definition { U64 pad; Fields* group; };
    for (I32 i=0;i<count;++i) {
        const auto& row=table[i];
        const auto def=(const Definition*)row.m_def;
        for (U32 j=0;j<def->group->count;++j) {
            I32 offset=def->group->fields[j]->offset;
            if (!fn((U8*)row.m_dst+offset,(const U8*)(row.m_10+offset))) return false;
        }
    }
    return true;
}

// @func 0x00bcd310
U32 sub_0bcd310(const Unk_FastFloatEntry* table,U32 count,void* owner,void* buf,U32* num) {
    U32 index=0;
    bool ok=floatFields(table,count,[&](void* addr,const void*) {
        Setting* s=findSetting(&g_1a7f8a0,0,addr,owner);
        if (!s) return false;
        ((Setting**)buf)[index++]=s;
        return true;
    });
    *num=ok?index:0;
    return ok;
}

// @func 0x00bcd6d0
bool FastSetSettingFloat(Control* c,void* addr,const void* src,Blend fn,U32 priority,void* owner,float t) {
    RECON_ASSERT(priority<=32000,"priority <= kMaxSettingPriority",SETTINGS_FILE,"FastSetSettingFloat",462);
    Setting* s=findSetting(c,0,addr,owner);
    if (!s) return false;
    setRecord(s,0,addr,src,4,fn,(Process*)owner,priority+1,t);
    if (owner) s->flags|=2;
    return true;
}

// @func 0x00bcd5f0
bool sub_0bcd5f0(const Unk_FastFloatEntry* table,I32 count,U32 priority,void* owner,float t) {
    return floatFields(table,count,[&](void* addr,const void* src) {
        return FastSetSettingFloat(&g_1a7f8a0,addr,src,sub_0bca240,priority,owner,t);
    });
}

// @func 0x00bcd8b0
bool FastApplyFloatRenderSettings(const Unk_FastFloatEntry* table,I32 count,void* buf,U32 num,
                                         U32 priority,void* owner,float t) {
    U32 index=0;
    floatFields(table,count,[&](void* addr,const void* src) {
        Setting* s=((Setting**)buf)[index++];
        setRecord(s,0,addr,src,4,sub_0bca240,(Process*)owner,priority+1,t);
        if (owner) s->flags|=2;
        return true;
    });
    RECON_ASSERT(index==num,"settingIndex == numSettings",SETTINGS_FILE,"FastApplyFloatRenderSettings",947);
    return true;
}
