#pragma once
// TU 433 inferred field layouts and declarations.
#include "unk/game-net.h"
#include "unk/state-script.h"
#include <string.h>
extern U8 g_15d1a00[];
extern U32 g_15dd3ac;
I32 sub_03e3300(void*,I32);
bool sub_03bbdd0(const U64*,I32);
U32 sub_039cb70(void*);
void* sub_00fad40(Unk_ScriptPointer*);
namespace Unk_Unlock433 {
template<class T> struct List { U32 count; T* rows; };
struct Requirement { U32 kind,key; I32 value; };
struct Entry {
    U32 index,category,id,unknown;
    I32 variant;
    List<Requirement>* requirements;
    U32 product;
};
static_assert(sizeof(Entry)==40,"unlock record");
struct Manager {
    U64 bits[2][16];
    Unk_ScriptPointer symbol;
};
inline List<Entry>* table(void* mgr)
{
    return (List<Entry>*)Unk_ScriptPointerGet(&((Manager*)mgr)->symbol);
}
inline bool owned(U32 id)
{
    return sub_03bbdd0((const U64*)g_15c3398,id);
}
inline U32& word(I32 user,U32 index,U32 base=0x205)
{
    return ((U32*)((U8*)g_15c1f80+user*0xf170+0xd0))[base+(index>>5)];
}
inline U32 mask(U32 index) { return 1u<<(index&31); }
inline bool seen(I32 user,Entry* e) { return (word(user,e->index)&mask(e->index))!=0; }
}
bool sub_0405fa0(void*,I32,const Unk_Unlock433::Requirement*);
bool sub_0405f20(void*,I32,const Unk_Unlock433::List<Unk_Unlock433::Requirement>*);
bool sub_04061b0(void*,I32,void*);
bool sub_0406d00(void*,I32,U32,I32);
namespace Unk_Unlock433 {
inline bool pending(void* mgr,I32 user,Entry* e)
{
    return !seen(user,e) && sub_0405f20(mgr,user,e->requirements);
}
inline void mark(void* mgr,I32 user,Entry* e)
{
    if (pending(mgr,user,e))
        word(user,e->index)|=mask(e->index);
}
inline Entry* enumerate(void* mgr,I32 user,U32 wanted,U32& count)
{
    auto* list=table(mgr);
    auto* bits=((Manager*)mgr)->bits[user];
    bool grouped=false;
    for (U32 i=0;i<list->count;++i) {
        if (bits[i>>6]&(1ull<<(i&63)))
            continue;
        auto* e=list->rows+i;
        if (!sub_0405f20(mgr,user,e->requirements))
            continue;
        if (e->category<=5 && (0x32u&mask(e->category))) {
            if (grouped)
                continue;
            grouped=true;
        }
        if (count==wanted)
            return e;
        ++count;
    }
    return nullptr;
}
}

const void* LookupPointerOrDefault(U32,const void*);
