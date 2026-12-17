// TU 67. Bonus substitutions. The two sets share the level hook table
// at 0x147b1a0. The Ellie hat has its own load and readiness callbacks.
#include "unk/game-object.h"
#include "unk/level.h"
#include "unk/save.h"
#include <string.h>
extern void* const g_147b1a0[];
extern void* g_1644c70;
Unk_156aad0 g_156aad0;
Level* sub_079f6c0(const Unk_LevelMgr*,U32);
const void* LookupPointer(U32);

namespace {
using Bonus=Unk_156aad0;
struct Replacement {const char* name; U32 id;};
template<class T> struct Array {I32 n; const T* data;};
struct Set {
    const char* prefix;
    U8 pad[8];
    const Array<U32>* levels;
    U8 pad18[8];
    const Array<Replacement>* variants;
    U8 pad28[8];
    const Array<U32>* first;
    const Array<Replacement>* firstVariants;
    const Array<U32>* second;
    const Array<Replacement>* secondVariants;
};
bool enabled() {return sub_0810ac0().m_value!=g_1647ac4.m_value;}
bool contains(const Array<U32>* list,U32 key)
{
    for(I32 i=0;i<list->n;i++) if(list->data[i]==key) return true;
    return false;
}
bool remap(Bonus* b,U32* id,const char** name,U32 key,I32 index,bool hat)
{
    auto set=(const Set*)LookupPointer(key);
    const Array<Replacement>* list;
    if(contains(set->first,*id)) {
        if(hat) b->m_hatRequested=true;
        if(index<0) return true;
        list=set->firstVariants;
    } else {
        if(index<0 || !contains(set->second,*id)) return false;
        list=set->secondVariants;
    }
    if(index<list->n) {
        *id=list->data[index].id;
        if(name) *name=list->data[index].name;
    }
    return true;
}
}

// @func 0x00062240
void sub_0062240(Unk_156aad0* b)
{
    b->table=g_147b1a0+2;
    b->m_08=b->m_0c=b->m_10=b->m_14=b->m_18=-1;
    b->m_hatRequested=false;
    g_1644c70=&g_156aad0;
}

// @func 0x00062280
void sub_0062280(Unk_156aad0* b) {b->m_hatRequested=false;}

// @func 0x00062290
void sub_0062290(Unk_156aad0* b,const char** name,U32* id)
{
    if(b->m_0c>=0 && enabled() && remap(b,id,name,0x9cb6ad64,b->m_0c,false)) return;
    if((b->m_14>=0 || b->m_18>=0) && enabled()) remap(b,id,name,0xecf46f98,b->m_14,true);
}

// @func 0x00062410
void sub_0062410(Unk_156aad0* b,void* loader)
{
    if(b->m_18>=0 && b->m_hatRequested) {
        using Load=void(*)(void*,const char**,U32);
        Load load=(Load)(**(void***)loader);   // Q14: slot loaded before the name, as the image does
        const char* name="ellie-bonus-hat-a";
        load(loader,&name,0x402472ac);
    }
}

// @func 0x00062460
void sub_0062460(Unk_156aad0* b) {b->m_hatRequested=false;}

// @func 0x00062470
void sub_0062470(Unk_156aad0* b,U32* id)
{
    if(b->m_0c>=0 && enabled() && remap(b,id,nullptr,0x9cb6ad64,b->m_0c,false)) return;
    if(enabled() && (b->m_14>=0 || b->m_18>=0)) remap(b,id,nullptr,0xecf46f98,b->m_14,true);
}

// @func 0x000625d0
bool sub_00625d0(Unk_156aad0* b)
{
    bool ready=true;   // Q14: single result variable gives the image's shared exit
    if(b->m_18>=0 && b->m_hatRequested && enabled()) {
        auto level=sub_079f6c0(Unk_GetLevelMgr(),0x402472ac);
        if (!level || (!sub_079bb70(level) && level->m_state!=13))
            ready=false;
    }
    return ready;
}

// @func 0x00062650
void sub_0062650(Unk_156aad0* b,U32* id,const char** name)
{
    if(b->m_08<0 && b->m_10<0) return;
    static const U32 keys[]={0x9cb6ad64,0x711936af,0x1703d4d8,0xecf46f98,0x9e9df399,0x5274e533,0x1ffd08d4};
    for(int i=0;i<7;i++) {
        I32 index=i<3?b->m_08:b->m_10;
        if(index<0) continue;
        auto set=(const Set*)LookupPointer(keys[i]);
        if(*name && strncmp(*name,set->prefix,strlen(set->prefix))) continue;
        if(contains(set->levels,*id) && index<set->variants->n) {
            *name=set->variants->data[index].name;
            *id=set->variants->data[index].id;
            return;
        }
    }
}

// The first entry of the set's second list equal to *id whose variant index is in range
// replaces *id; the index is read at each matching entry [V 0x62955..0x6295f].
static inline bool remapSecond(U32* id,U32 key,const I32* pIndex)
{
    auto set=(const Set*)LookupPointer(key);
    for(I64 k=0;k<set->second->n;k++) {
        if(*id==set->second->data[k] && *pIndex<set->secondVariants->n) {
            *id=set->secondVariants->data[*pIndex].id;
            return true;
        }
    }
    return false;
}

// @func 0x000628a0
void sub_00628a0(Unk_156aad0* b,U32* id,NdGameObject* obj)
{
    if(!obj || !obj->vf_138()) return;
    auto data=obj->vf_138();
    bool def=false;
    auto value=sub_079ea80(*(Unk_EntityDbTable**)(data+0x68),0x47f1e8c3);
    if(!value || !sub_079eb50(value,&def)) return;
    // Q14: enabled() written out here so its temporaries sit below def in the frame
    if(b->m_0c>=0 && sub_0810ac0().m_value!=g_1647ac4.m_value && remapSecond(id,0x9cb6ad64,&b->m_0c)) return;
    if(b->m_14>=0 && sub_0810ac0().m_value!=g_1647ac4.m_value && remapSecond(id,0xecf46f98,&b->m_14)) return;
}

// @func 0x000629f0
void sub_00629f0() {sub_0062240(&g_156aad0);}
