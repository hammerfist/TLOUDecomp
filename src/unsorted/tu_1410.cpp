// TU 1410, 0xc0bbb0..0xc0e009, 45 functions. No source path string.
// Module inferred from neighbouring ndlib/net units.
#include "unk/nd-tu-statics.h"
#include "unk/net-tu1410.h"

// @func 0x00c0bbb0 sym=_ZL11sub_0c0bbb0PcmPKcz
// @func 0x00c0bc70 sym=_ZL11sub_0c0bc70PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c0bbb0,sub_0c0bc70)

using namespace Unk_Friends;

// @func 0x00c0bd90
void sub_0c0bd90(void* self)
{
    State* s=(State*)self;
    s->field58=0;
    s->deadline=0;
    resetHandle(&s->worker);
    resetHandle(&s->lock,true);
    resetHandle(&s->metWorker);
    resetHandle(&s->entryLock,true);
    resetHandle(&s->addThread);
    resetHandle(&s->fbWorker);
    s->id={};
    s->field5c=0;
    s->posting=s->reload=false;
    memset(s,0,0x20);
    s->a=s->b=nullptr;
    s->ids=nullptr;
}

// @func 0x00c0bfa0
void sub_0c0bfa0(void* self,int friends,int recent,Unk_NetSession* party)
{
    State* s=(State*)self;
    s->party=party;
    Unk_AllocContext ctx={20};
    s->capacity=friends;
    s->count=0;
    auto* entries=(Entry*)sub_0c812c0(sizeof(Entry)*s->capacity,&ctx,8);
    for (unsigned i=0;i<s->capacity;i++) {
        entries[i].name[0]=0;
        entries[i].socialId=0;
    }
    s->friends=entries;
    s->recentCapacity=recent;
    s->recentCount=0;
    auto* met=(Recent*)sub_0c812c0(sizeof(Recent)*s->recentCapacity,&ctx,8);
    for (unsigned i=0;i<s->recentCapacity;i++)
        met[i].status=0;
    s->met=met;
    s->maxIds=16;
    s->idCount=0;
    s->ids=(Unk_NpId*)sub_0c812c0(16*sizeof(Unk_NpId),&ctx,8);
    s->a=(int*)sub_0c81270(0x1b4,&ctx,8);
    s->a[108]=0;
    s->b=(int*)sub_0c81270(0x1b4,&ctx,8);
    s->b[108]=0;
    memset(&s->field58,0,0x6c);
    s->needRefresh=true;
    Unk_MutexDesc desc;
    desc.field_00=0;
    sub_0c81730(&desc,"Load Friends and Players Met");
    CreateMutex(&desc,&s->lock);
    desc.field_00=1;
    sub_0c81730(&desc,nullptr);
    CreateMutex(&desc,&s->entryLock);
    Lock(&s->lock,~0u);
    Unk_ThreadAttr attr={0x10000,0x2bb,~0u,1,"Load Friends and Players Met"};
    s->reload=false;
    s->worker=CreateThread(&attr,sub_0c0c230,self);
    Unlock(&s->lock);
}

// @func 0x00c0c230
void* sub_0c0c230(void* self)
{
    sub_0c0c250(self);
    return nullptr;
}

// @func 0x00c0c240
void sub_0c0c240()
{
    sub_0c823c0(nullptr);
}

// @func 0x00c0c250
void sub_0c0c250(void* self)
{
    State* s=(State*)self;
    InitializeThreadAllocStack();
    for (;;) {
        if (!s->count) {
            const char* id=(const char*)g_1524a70.field_10+0x38;
            g_1a92110.sub_0c09cb0(id,title());
        }
        Lock(&s->lock,~0u);
        if (!s->reload)
            break;
        s->reload=false;
        s->count=0;
        Unlock(&s->lock);
    }
    s->worker={};
    Unlock(&s->lock);
    sub_0c7dc10();
    sub_0c823c0(nullptr);
}

// @func 0x00c0c320
void sub_0c0c320(void* self)
{
    State* s=(State*)self;
    join(s);
    sub_0c0c470(s);
    if (s->friends) sub_0c81070(s->friends);
    memset(s,0,16);
    if (s->met) sub_0c81070(s->met);
    memset(&s->recentCount,0,16);
    if (s->ids) sub_0c81070(s->ids);
    if (s->a) sub_0c81050(s->a);
    s->a=nullptr;
    if (s->b) sub_0c81050(s->b);
    s->b=nullptr;
    s->id={};
    s->field5c=0;
}

// @func 0x00c0c410
void Unk_1a92210::sub_0c0c410()
{
    join((State*)this);
}

// @func 0x00c0c470
void sub_0c0c470(void* self)
{
    memset(((State*)self)->data,0,96);
    ScopedTempAllocator temp("",0,"");
    if (auto* text=title()) {
        g_1a92110.sub_0c09990(text);
        g_1a92110.sub_0c09b00();
    }
}

// @func 0x00c0c510
void Unk_1a92210::sub_0c0c510()
{
    State* s=(State*)this;
    Lock(&s->lock,~0u);
    if (sub_0c82090(&s->worker))
        s->reload=true;
    else {
        Unk_ThreadAttr attr={0x10000,0x2bb,~0u,1,"Reload Friends and Players Met"};
        s->count=0;
        s->reload=false;
        s->worker=CreateThread(&attr,sub_0c0c230,s);
    }
    Unlock(&s->lock);
}

// @func 0x00c0c5d0 sym=_ZN11Unk_1a9221011sub_0c0c5d0EPKvi
void insertFriend(Unk_1a92210* self,const void* user,const void* data)
{
    State* s=(State*)self;
    Lock(&s->entryLock,~0u);
    if (Entry* existing=lookup(s,(const char*)user))
        existing->dirty=true;
    else if (s->count<s->capacity) {
        Entry& e=s->friends[s->count++];
        memcpy(e.friendData,user,sizeof e.friendData);
        if (data) memcpy(e.data,data,sizeof e.data);
        e.dirty=!data;
    }
    Unlock(&s->entryLock);
}

// @func 0x00c0c740
void Unk_1a92210::sub_0c0c740(const void* user,const void* data,int status)
{
    State* s=(State*)this;
    Lock(&s->entryLock,~0u);
    if (!lookup(s,(const char*)user) && s->count<s->capacity) {
        Entry& e=s->friends[s->count++];
        memcpy(e.friendData,user,sizeof e.friendData);
        e.status=status;
        if (data) memcpy(e.data,data,sizeof e.data);
        e.dirty=false;
    }
    Unlock(&s->entryLock);
}

// @func 0x00c0c890
void sub_0c0c890(void* self)
{
    State* s=(State*)self;
    InitializeThreadAllocStack();
    g_1a92110.sub_0c0a9b0(s->idCount,s->ids,s->description);
    s->addThread={};
    sub_0c7dc10();
    sub_0c823c0(nullptr);
}

// @func 0x00c0c8e0
void sub_0c0c8e0(Unk_1a92210* self,const Unk_NpId* ids,int count,int flag,const char* text)
{
    State* s=(State*)self;
    if (!count || (uint8_t)flag!=1 || sub_0c82090(&s->addThread))
        return;
    s->idCount=0;
    for (unsigned i=0;i<(unsigned)count;i++)
        if (ids[i].data[0] && s->idCount<s->maxIds) {
            s->ids[s->idCount++]=ids[i];
            s->needRefresh=true;
        }
    if (s->idCount) {
        Unk_ThreadAttr attr={0x20000,0x2bb,~0u,0,"Add Players Met"};
        s->description=text;
        s->addThread=CreateThread(&attr,sub_0c0ca00,s);
    }
}

// @func 0x00c0ca00
void* sub_0c0ca00(void* self)
{
    sub_0c0c890(self);
    return nullptr;
}

// @func 0x00c0ca50
int sub_0c0ca50(void* ctx,int type,const Unk_JsonValue* value)
{
    NameResult* result=(NameResult*)ctx;
    // Q14: Handle the string value before the property-name case.
    if (type == 10 && result->requested) {
        strncpy(result->name,value->vu.str.value,128);
        result->requested = 0;
    } else if (type == 11 && !strcmp(value->vu.str.value,"name")) {
        result->requested = 1;
    }
    return 1;
}

// @func 0x00c0cab0
void sub_0c0cab0(void* self)
{
    State* s=(State*)self;
    InitializeThreadAllocStack();
    {
        // Q14: own scope, so that it shares its stack slot with url [V 0xc0cad3, 0xc0cb4f].
        Unk_AllocContext ctx={20};
        PushAllocator(&ctx,"",0,"");
    }
    NameResult result;
    result.requested=0;
    result.name[0]=0;
    Unk_JsonConfig config;
    init_JSON_config(&config);
    config.callback=sub_0c0ca50;
    config.callback_ctx=&result;
    Unk_JsonParser* parser=new_JSON_parser(&config);
    // Original bug: 0x100 bytes of stack, but the size passed is 0x200 [V 0xc0cb60].
    char url[256];
    snprintf(url,512,"https://graph.facebook.com/%lld?fields=name&access_token=%s",
             (long long)s->fbId,g_16e45e0.sub_098bcf0());
    sub_0990a90(url,nullptr,sub_0c0cbd0,parser);
    delete_JSON_parser(parser);
    strcpy(s->fbName,result.name);
    PopAllocator();
    s->fbWorker={};
    sub_0c7dc10();
    sub_0c823c0(nullptr);
}

// @func 0x00c0cbd0
int sub_0c0cbd0(void* context,const char* data,int length)
{
    auto* parser=(Unk_JsonParser*)context;
    if (data) {
        for (int i=0;i<length;i++)
            JSON_parser_char(parser,data[i]);
    } else {
        JSON_parser_done(parser);
    }
    return 0;
}

// @func 0x00c0cc20
void Unk_1a92210::sub_0c0cc20(const char* id,int)
{
    if (!id) return;
    State* s=(State*)this;
    Lock(&s->entryLock,~0u);
    for (unsigned long i=0;i<s->count;i++)
        if (!strcmp(id,s->friends[i].friendData))
            s->friends[i].dirty=true;
    Unlock(&s->entryLock);
}

// @func 0x00c0ccb0
void sub_0c0ccb0(void* list)
{
    State* s=(State*)list;
    if (sub_0c82090(&s->worker))
        return;
    Lock(&s->entryLock,~0u);
    int dirty=0;
    for (unsigned i=0;i<s->count;i++)
        dirty+=s->friends[i].dirty;
    if (dirty>4)
        ((Unk_1a92210*)s)->sub_0c0c510();
    else {
        for (unsigned i=0;i<s->count;i++)
            if (s->friends[i].dirty)
                sub_0c0d040(&s->friends[i]);
    }
    if (s->count>=2) {
        Entry* entries=s->friends;
        unsigned n=s->count;
        ScopedTempAllocator temp("",0,"");
        size_t bytes=n*sizeof(Entry);
        auto* stack=(int*)::operator new[](bytes);
        sub_0c0da90(entries,n,sub_0c0d110,stack,bytes);
    }
    if (!sub_0c82090(&s->fbWorker) && g_16e45e0.sub_098bcf0()) {
        if (s->fbId) {
            if (Entry* found=sub_0c0d140(s,s->fbUser.data)) {
                strncpy(found->name,s->fbName,128);
                found->socialId=s->fbId;
            }
            s->fbId=0;
        }
        for (unsigned i=0;i<s->count;i++) {
            Entry& entry=s->friends[i];
            if (entry.socialId && !entry.name[0]) {
                memcpy(&s->fbUser,entry.friendData,sizeof s->fbUser);
                s->fbId=entry.socialId;
                Unk_ThreadAttr attr={0x10000,0x2bb,~0u,0,"Get Facebook name"};
                s->fbWorker=CreateThread(&attr,sub_0c0d1c0,s);
                break;
            }
        }
    }
    Unlock(&s->entryLock);
}

// @func 0x00c0d040
void sub_0c0d040(Entry* entry)
{
    memset(entry->data,0,sizeof entry->data);
    int bytes;
    if (g_1a92110.sub_0c09b80(entry->friendData,&entry->status,title(),entry->data,
                               sizeof entry->data,&bytes)<0) {
        sub_0c84ff0(22,1);
        sub_0c84ff0(22,0);
    }
    entry->dirty=false;
}

// @func 0x00c0d110
int sub_0c0d110(const Entry* a,const Entry* b)
{
    if (a->status<b->status)
        return 1;
    if (a->status>b->status)
        return -1;
    return strcasecmp(a->friendData,b->friendData);
}

// @func 0x00c0d140
Entry* sub_0c0d140(void* self,const char* name)
{
    State* s=(State*)self;
    if (sub_0c82090(&s->worker)) return nullptr;
    // Q14: Compare the current entry first and advance it with the slot index.
    Entry* entry = s->friends;
    for (unsigned i = 0; i < s->count; ++i, ++entry) {
        if (!strcmp(entry->friendData, name)) return entry;
    }
    return nullptr;
}

// @func 0x00c0d1c0
void* sub_0c0d1c0(void* self)
{
    sub_0c0cab0(self);
    return nullptr;
}

// @func 0x00c0d1d0
void sub_0c0d1d0(void* self)
{
    State* s=(State*)self;
    if (!sub_0c82090(&s->metWorker) && s->needRefresh) {
        s->recentCount=0;
        Unk_ThreadAttr attr;   // Q14: set by member, not from a constant image
        attr.field_00=0x10000;
        attr.field_08=0x2bb;
        attr.m_cpuAffinity=~0u;
        attr.field_10=0;
        strcpy(attr.field_14,"Load Players Met");
        s->metWorker=CreateThread(&attr,sub_0c0d260,s);
        s->needRefresh=false;
    }
}

// @func 0x00c0d260
void* sub_0c0d260(void*)
{
    sub_0c823c0(nullptr);
    return nullptr;
}

// @func 0x00c0d270
uint8_t* sub_0c0d270(void* self,const Unk_NpId* id)
{
    auto* s = (State*)self;
    if (sub_0c82090(&s->worker)) return nullptr;
    // Q14: Compare the current entry first and return its address directly.
    Entry* entry = s->friends;
    for (size_t i = 0; i < s->count; ++i, ++entry) {
        if (!strcmp(entry->friendData, id->data))
            return (uint8_t*)entry;
    }
    return nullptr;
}

// @func 0x00c0d2f0
void* sub_0c0d2f0(void* self,int sid)
{
    State* s=(State*)self;
    if (sub_0c82090(&s->worker))
        return nullptr;
    for (unsigned i = 0; i < s->count; ++i) {
        // Q14: Return the entry whose name was hashed, without reloading the array.
        auto& entry = s->friends[i];
        if (StringToStringId(entry.friendData, true) == (unsigned)sid)
            return &entry;
    }
    return nullptr;
}

// @func 0x00c0d380
void* sub_0c0d380(void* self,int sid)
{
    return sub_0c0d2f0(self,sid);
}

// @func 0x00c0d410
int sub_0c0d410(void* self,const Unk_NpId* id)
{
    auto* s = (State*)self;
    // Q14: Compare the stored name first and compute the index from the matching entry.
    auto find = [s, id]() -> Entry* {
        if (sub_0c82090(&s->worker)) return nullptr;
        for (unsigned i = 0; i < s->count; ++i)
            if (!strcmp(s->friends[i].friendData, id->data))
                return &s->friends[i];
        return nullptr;
    };
    auto* entry = find();
    return entry ? entry - s->friends : -1;
}

// @func 0x00c0d4b0
Recent* sub_0c0d4b0(void* self,const Unk_NpId* id)
{
    State* s=(State*)self;
    if (sub_0c82090(&s->worker))
        return nullptr;
    // Q14: Use the same recent-list base for the comparison and the returned entry.
    auto* entriesBase = s->met;
    for (unsigned i=0;i<s->recentCount;i++)
        if (!strcmp(entriesBase[i].id.data,id->data))
            return &entriesBase[i];
    return nullptr;
}

// @func 0x00c0d520
uint8_t* sub_0c0d520(void* user)
{
    Entry* e=(Entry*)user;
    uint8_t* result;   // Q14: result variable and one condition, for the shared exit
    using GetVersion=uint32_t (*)(void*,int,int);
    void* net;
    if (e->status==4 && (net=g_1524a70.field_10,
                         *(uint32_t*)e->data==(*(GetVersion**)net)[0](net,0,0)))
        result=e->data;
    else
        result=nullptr;
    return result;
}

// @func 0x00c0d570
bool sub_0c0d570(const void* user)
{
    auto* s=(State*)&g_1a92210;
    return s->party->sub_099fbe0(((const Entry*)user)->friendData)!=nullptr;
}

// @func 0x00c0d5a0
void sub_0c0d5a0(void* self)
{
    State* s=(State*)self;
    InitializeThreadAllocStack();
    {
        ScopedTempAllocator temp("",0,"");
        sub_09ab1b0(g_16f77e0,s->data,96);
        if (g_1a92110.sub_0c09a40(s->data,96)<0) {
            memset(s->data,0,96);
            s->deadline=now()+3000;
        }
        s->posting=false;
    }
    sub_0c7dc10();
}

// @func 0x00c0d650 sym=_ZN11Unk_1a9221011sub_0c0d650EPK17Unk_1a92210Status
void updatePresence(Unk_1a92210* self,const Unk_1a92210Status* status)
{
    State* s=(State*)self;
    if (((uint8_t*)g_1524a70.field_10)[0x30]) return;
    int time=now();
    if (time<s->deadline) return;
    s->deadline=time+3000;
    if (memcmp(s->data,status,96) && !s->posting) {
        memcpy(s->data,status,96);
        s->posting=true;
        Unk_ThreadAttr attr={0x10000,0x2bb,~0u,0,"Update My Presence"};
        CreateThread(&attr,sub_0c0d740,s);
    }
}

// @func 0x00c0d740
void* sub_0c0d740(void* self)
{
    sub_0c0d5a0(self);
    return nullptr;
}

// @func 0x00c0d7f0
uint8_t* sub_0c0d7f0(void*,void* social,uint64_t id)
{
    struct CachedEntry : Entry {
        CachedEntry() { name[0]=0; socialId=0; }
    };
    static CachedEntry entry;
    auto* f=((Unk_Facebook*)social)->sub_098c170(id);
    if (!f) return nullptr;
    entry.socialId=id;
    strcpy(entry.name,f->m_name);
    if (f->m_pNpId)
        memcpy(entry.friendData,f->m_pNpId,sizeof(Unk_NpId));
    else
        strcpy(entry.friendData,"facebook");
    if (f->field_18)
        memcpy(entry.data,(const void*)f->field_18,(int32_t)f->field_14);
    entry.status=f->field_10==0 ? 0 : 4;   // Q14: test order
    return (uint8_t*)&entry;
}

// @func 0x00c0d8e0
bool sub_0c0d8e0(void* user)
{
    if (!sub_0c0d520(user)) return false;
    int status=((Entry*)user)->status;
    return status==3 || status==4;
}

// @func 0x00c0d930
uint32_t sub_0c0d930(const void* user)
{
    return StringToStringId(((const Entry*)user)->friendData,true);
}

// @func 0x00c0d940
bool sub_0c0d940(const void* user)
{
    return ((const Entry*)user)->status!=0;
}

// @func 0x00c0d950
bool sub_0c0d950(void* user)
{
    return sub_0c0d520(user) && ((Entry*)user)->status==4;
}

// @func 0x00c0d9b0
int sub_0c0d9b0(const Unk_NpId* id)
{
    return sub_0c0d410(&g_1a92210,id);
}

// @func 0x00c0da50
int Unk_1a92210::sub_0c0da50()
{
    State* s=(State*)this;
    int count=0;
    for (unsigned i=0;i<s->count;i++)
        count+=s->friends[i].status!=0;
    return count;
}

// @func 0x00c0da90
void sub_0c0da90(Entry* a,int n,Compare cmp,int* stack,unsigned bufferSize)
{
    // Same bigsort.h template as sub_098c3a0, with 0x250-byte entries.
    int lo=0, hi=n-1, depth=0;
    Entry pivot;
    pivot.name[0]=0;
    pivot.socialId=0;
    for (;;) {
        if (hi-lo<7) {
            for (int j=lo+1;j<=hi;j++) {
                pivot=a[j];
                int i=j-1;
                while (i>=0 && cmp(&a[i],&pivot)>0) {
                    a[i+1]=a[i];
                    --i;
                }
                a[i+1]=pivot;
            }
            if (!depth) break;
            hi=stack[depth--];
            lo=stack[depth--];
            continue;
        }
        exchange(a[(lo+hi)>>1],a[lo+1]);
        if (cmp(&a[lo],&a[hi])>0) exchange(a[lo],a[hi]);
        if (cmp(&a[lo+1],&a[hi])>0) exchange(a[lo+1],a[hi]);
        if (cmp(&a[lo],&a[lo+1])>0) exchange(a[lo],a[lo+1]);
        int i=lo+1, j=hi;
        pivot=a[i];
        for (;;) {
            do { ++i; } while (i<=j && cmp(&a[i],&pivot)<0);
            do { --j; } while (j>=i && cmp(&a[j],&pivot)>0);
            if (j<i) break;
            exchange(a[i],a[j]);
        }
        a[lo+1]=a[j];
        a[j]=pivot;
        depth+=2;
        RECON_ASSERT(depth<=(int)bufferSize,"jstack <= (I32)bufferSize",
                     ".\\corelib/util/bigsort.h","QuickSort",79);
        if (hi-i+1>=j-lo) {
            stack[depth]=hi;
            stack[depth-1]=i;
            hi=j-1;
        } else {
            stack[depth]=j-1;
            stack[depth-1]=lo;
            lo=i;
        }
    }
}
