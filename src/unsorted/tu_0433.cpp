// TU 433 (game/net), no source path. Reconstructed by netlead.
#include "unk/net-unit-433.h"

using namespace Unk_Unlock433;

// @func 0x00405da0
void sub_0405da0(void* mgr)
{
    auto* m=(Manager*)mgr;
    memset(m->bits,0,sizeof m->bits);
    Unk_ScriptPointer symbol={nullptr,-1,0xe2e8998e,nullptr};
    sub_002e8f0(&symbol);
    m->symbol=symbol;
}

// @func 0x00405e40
void* sub_0405e40(void* mgr,U32 index)
{
    auto* p=&((Manager*)mgr)->symbol;
    if (index>=((List<Entry>*)sub_00fad40(p))->count)
        return nullptr;
    return &((List<Entry>*)sub_00fad40(p))->rows[index];
}

// @func 0x00405e90
void* sub_0405e90(void* mgr,U32 id,I32 variant)
{
    auto* list=table(mgr);
    for (U32 i=0;i<list->count;++i) {
        auto* e=list->rows+i;
        if (e->id==id && e->variant==variant)
            return e;
    }
    return nullptr;
}

// @func 0x00405f20
bool sub_0405f20(void* mgr,I32 user,const List<Requirement>* list)
{
    if (!g_151f734[0xea])
        for (U32 i=0;i<list->count;++i)
            if (!sub_0405fa0(mgr,user,list->rows+i))
                return false;
    return true;
}

// @func 0x00405fa0
bool sub_0405fa0(void* mgr,I32 user,const Requirement* r)
{
    // Jump table at 0x10d6948.
    switch (r->kind) {
    case 1: return (U32)sub_03e3300(g_15d1a00,user)+1u>=(U32)r->value;
    case 2: return (U32)sub_03e3300(g_15d1a00,user)+1u<(U32)r->value;
    case 3: return sub_04061b0(mgr,user,sub_0405e90(mgr,r->key,0));
    case 4: return owned(r->value);
    case 5: return false;
    case 6: return (I32)sub_039cb70(g_159b218)>=r->value;
    case 7: case 8: case 9: {
        U32 offsets[]={0x1ad8,0x1be0,0x1e54};
        auto* data=(U8*)sub_03a6f50(g_15c1f80);
        return *(I32*)(data+offsets[r->kind-7])>=r->value;
    }
    default: return true;
    }
}

// @func 0x004061b0
bool sub_04061b0(void* mgr,I32 user,void* item)
{
    auto* e=(Entry*)item;
    return !e || g_151f734[0xea] || (e->product && owned(e->product)) ||
        sub_0405f20(mgr,user,e->requirements);
}

// @func 0x00406250
bool sub_0406250(void* mgr,I32 user,U32 id,I32 variant)
{
    return g_151f734[0xea] || sub_04061b0(mgr,user,sub_0405e90(mgr,id,variant));
}

// @func 0x004063a0
void sub_04063a0(void* mgr,U32 user)
{
    auto& bits=((Manager*)mgr)->bits[user];
    memset(bits,0,sizeof bits);
    if (g_151f734[0xb3])
        return;
    auto* list=table(mgr);
    for (U32 i=0;i<list->count;++i)
        if (sub_0405f20(mgr,user,list->rows[i].requirements))
            bits[i>>6]|=1ull<<(i&63);
}

// @func 0x004064f0
U32 sub_04064f0(void* mgr,U32 user)
{
    if (g_151f734[0xb3])
        return ((List<Entry>*)sub_00fad40(&((Manager*)mgr)->symbol))->count;
    U32 count=0;
    enumerate(mgr,user,~0u,count);
    return count;
}

// @func 0x004066c0
void* sub_04066c0(void* mgr,U32 user,U32 index)
{
    if (g_151f734[0xb3])
        return sub_0405e40(mgr,index);
    U32 count=0;
    return enumerate(mgr,user,index,count);
}

// @func 0x004068e0
// TU420 compares EAX against 0 and 1, and 0x406a14 returns the full EBX value.
I32 sub_04068e0(void* mgr,I32 user,void* item)
{
    auto* e=(Entry*)item;
    if (!e)
        return 0;
    if ((word(user,e->index,0x1b8)&mask(e->index)) && e->product && owned(e->product))
        return 0;
    if (g_151f734[0xea] || (e->product && owned(e->product)))
        return 0;
    if (!sub_0405f20(mgr,user,e->requirements))
        return 1;
    // The write at 0x406a0d uses the base profile even for a nonzero user.
    word(0,e->index,0x1b8)|=mask(e->index);
    return 0;
}

// @func 0x00406a30
void sub_0406a30(void* mgr,I32 user,U32 id,I32 variant)
{
    if (auto* e=(Entry*)sub_0405e90(mgr,id,variant))
        mark(mgr,user,e);
}

// @func 0x00406b90
void sub_0406b90(void* mgr,I32 user,U32 id)
{
    auto* list=table(mgr);
    for (U32 i=0;i<list->count;++i)
        if (list->rows[i].id==id)
            mark(mgr,user,list->rows+i);
}

// @func 0x00406d00
bool sub_0406d00(void* mgr,I32 user,U32 id,I32 variant)
{
    auto* e=(Entry*)sub_0405e90(mgr,id,variant);
    return e && pending(mgr,user,e);
}

// @func 0x00406e30
bool sub_0406e30(void* mgr,I32 user,U32 id)
{
    auto* list=table(mgr);
    for (U32 i=0;i<list->count;++i)
        if (list->rows[i].id==id && pending(mgr,user,list->rows+i))
            return true;
    return false;
}

// @func 0x00406fa0
bool sub_0406fa0(void* mgr,I32 user,I32 a,I32 b,I32 c)
{
    U32 categories=(a<0 ? 0u : mask(a)) | ((b&c)<0 ? 0u : mask(b));
    auto* list=table(mgr);
    for (U32 i=0;i<list->count;++i)
        if ((categories&mask(list->rows[i].category)) && pending(mgr,user,list->rows+i))
            return true;
    return false;
}

// @func 0x00407300
bool sub_0407300(void* mgr,I32 user,U32 key)
{
    auto* items=(const List<U8>*)LookupPointerOrDefault(key,nullptr);
    // Q14: Compute the wide row offset before adding the table base.
    // Q14: The same address calculation is inlined in sub_0407150.
    if (items)
        for (U32 i=0;i<items->count;++i)
            if (sub_0406d00(mgr,user,*(U32*)((U64)i*80+items->rows),0))
                return true;
    return false;
}

// @func 0x00407150
bool sub_0407150(void* mgr,I32 user,const void* p)
{
    auto** fields=(const List<U32>**)p;
    const List<U32>* groups[]={fields[3],fields[4],fields[6]};
    for (auto* list:groups)
        if (list)
            for (U32 i=0;i<list->count;++i)
                if (sub_0407300(mgr,user,list->rows[i]))
                    return true;
    return false;
}

// @func 0x00407390
void* sub_0407390(void* mgr,I32 user,U32 id,I32 variant)
{
    auto* e=(Entry*)sub_0405e90(mgr,id,variant);
    if (e && e->requirements)
        for (U32 i=0;i<e->requirements->count;++i) {
            auto* r=e->requirements->rows+i;
            if (!sub_0405fa0(mgr,user,r))
                return r;
        }
    return nullptr;
}

// @func 0x004074b0
I32 sub_04074b0(void* mgr,I32 value)
{
    I32 best=0x7fffffff;
    if (auto* list=table(mgr))
        for (U32 i=0;i<list->count;++i) {
            auto* req=list->rows[i].requirements;
            for (U32 j=0;j<req->count;++j) {
                auto& r=req->rows[j];
                if (r.kind==6 && r.value>value && r.value<best)
                    best=r.value;
            }
        }
    return best==0x7fffffff ? 0 : best;
}

// @func 0x00407580
U32 sub_0407580(void* mgr,U32 value)
{
    I32 best=0;
    if (auto* list=table(mgr))
        for (U32 i=0;i<list->count;++i) {
            auto* req=list->rows[i].requirements;
            for (U32 j=0;j<req->count;++j) {
                auto& r=req->rows[j];
                if (r.kind==6 && r.value<=(I32)value && r.value>best)
                    best=r.value;
            }
        }
    return best;
}

// @func 0x00407640
void sub_0407640()
{
    g_15dd3ac=0;
    auto* m=(Manager*)g_15dd3b0;
    memset(m->bits,0,sizeof m->bits);
    m->symbol={nullptr,-1,0,nullptr};
}
