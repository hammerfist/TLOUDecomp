// TU 27. Unlocks, equipped extras and temporary rendering settings.
#include "unk/game-object.h"
#include "unk/game-trophy.h"
#include "unk/level.h"
#include "unk/menu-data.h"
#include "unk/save.h"
#include "unk/ndlib-io.h"
#include "unk/script.h"

extern U8 g_156aed8[],g_1a85e50[],*g_1512ac8;
extern float g_1518560,g_1518564,g_1518568;
struct Character;
Character* GetPlayer(I32);
Unk_TaskNode* sub_0835010(void*,U32);
bool sub_00571c0(void*,U32,U8);
bool sub_006ef60(void*,I32);
void sub_0bcb380(U32,I32*);
void sub_0bcb440(U32,float*);

namespace extras27 {
struct Condition { I32 type; U32 task; I32 index; };
struct Item {
    I32 bit;
    U32 category,id;
    U8 pad[8];
    I32 price;
    U32 field18;
    I32 value;
    Condition* rule;
};
struct Group { U32 id; I32 pad,count; Item* items; };
struct List { I32 count; Group* groups; };
struct State {
    U32 field00;
    U64 owned[4];
    I32 selected[5];
    U32 buying;
    bool bought;
    U32 changing;
    bool changed;
    U32 preset;
};
struct Snapshot { U64 owned[4]; I32 selected[5]; };
// The first four indices are copied as two pairs: each pair is loaded as one qword and stored as
// two dwords [V 0x33979..0x33992, 0x34290..0x342b0].  INFERRED: a two-dword type passed by value.
struct Pair { I32 a,b; };
inline void copyPair(I32* out,Pair pair) { out[0]=pair.a; out[1]=pair.b; }
static_assert(sizeof(Item)==0x28 && sizeof(Group)==24 && sizeof(State)==0x50,"extras layouts");
inline List* catalog() { return (List*)LookupPointer(0x855a9c58); }
inline State& state(void* ptr) { return *(State*)ptr; }
inline void save() { g_saveMgr.Request(1,g_1647ac0,10,0,4,-1,false); }
}
using namespace extras27;


// @func 0x00033920
void sub_0033920(void* ptr)
{
    State& s=state(ptr);
    s.field00=0;
    s.buying=0;
    s.bought=false;
    s.changing=0;
    s.changed=false;
    for (auto& mask:s.owned) mask=0;
    for (auto& value:s.selected) value=-1;
    s.preset=0;
}

// @func 0x00033970
Snapshot sub_0033970(void* ptr)
{
    Snapshot result;
    const State& s=state(ptr);
    memcpy(result.owned,s.owned,sizeof result.owned);
    copyPair(result.selected,*(const Pair*)s.selected);
    copyPair(result.selected+2,*(const Pair*)(s.selected+2));
    result.selected[4]=s.selected[4];
    return result;
}

// @func 0x00034290
void sub_0034290(const U32* data)
{
    auto* out=(I32*)&g_156aad0.m_08;
    copyPair(out,*(const Pair*)(data+10));
    copyPair(out+2,*(const Pair*)(data+12));
    out[4]=data[14];
}

// @func 0x00033e00
bool sub_0033e00(void*,const Condition* rule)
{
    auto overrideFlag=[] { return *(I32*)((U8*)g_156a488+0x34d4)!=0; };
    switch (rule->type) {
    case 1:
        if (!overrideFlag()) {
            auto* task=sub_0835010(g_164a780,rule->task);
            if (task) return *(I16*)((U8*)task+0x6a)>=0;
        }
        return true;
    case 2:
        for (I32 i=rule->index;i<6;i++)
            if (sub_00571c0(g_156a488,U32(i),U8(1))) return true;
        return false;
    case 3: return overrideFlag();
    case 4:
        if (overrideFlag() && sub_006ef60(g_156aed8,rule->index)) return true;
        return false;
    case 5: return *((U8*)&g_15686f0+0x58+rule->index)!=0;
    default: return true;
    }
}

// @func 0x000339a0
void sub_00339a0(void* ptr,const Snapshot* data)
{
    State& s=state(ptr);
    __builtin_memcpy(s.owned,data->owned,32);
    List* list=catalog();
    __builtin_memcpy(s.selected,data->selected,20);
    sub_0034290((U32*)ptr);
    if (!list) return;
    for (int i=0;i<list->count;i++) {
        auto& g=list->groups[i];
        for (int j=0;j<g.count;j++) {
            auto& item=g.items[j];
            U32 k=item.category;
            if ((k==0||k==2) && data->selected[k]==item.value && !sub_0033e00(&g.count,item.rule)) {
                s.selected[k]=-1;
                if (k==0) g_156aad0.m_08=-1;
                else g_156aad0.m_10=-1;
            }
        }
    }
}

// @func 0x00033b40
bool sub_0033b40(void* ptr,void* p)
{
    return p && !sub_0033e00(ptr,((Item*)p)->rule);
}

// @func 0x00033b60
I32 sub_0033b60(void* ptr,void* p)
{
    auto* it=(Item*)p;
    return it && it->category<5?state(ptr).selected[it->category]:-1;
}

// @func 0x00033ba0
void sub_0033ba0(void* ptr,void* p)
{
    auto* it=(Item*)p;
    if (it && it->category<5) {
        I32& value=state(ptr).selected[it->category];
        value=value==it->value?-1:it->value;
    }
}

// @func 0x00033c20
void* sub_0033c20(void*,U32 id)
{
    if (List* list=catalog()) {
        for (int i=0;i<list->count;i++) {
            auto& g=list->groups[i];
            for (int j=0;j<g.count;j++)
                if (g.items[j].id==id) return g.items+j;
        }
    }
    return nullptr;
}

// @func 0x00033ca0
bool sub_0033ca0(void* ptr)
{
    if (List* list=catalog()) {
        for (int i=0;i<list->count;i++) {
            auto& g=list->groups[i];
            if (g.id==0xf268e6d)
                for (int j=0;j<g.count;j++)
                    if (!sub_0033d40(ptr,g.items+j)) return false;
        }
    }
    return true;
}

// @func 0x00033d40
bool sub_0033d40(void* ptr,void* p)
{
    if (!p) return false;
    U64 bit=(U64)(I64)((Item*)p)->bit;   // sign-extended (movsxd), then shifted unsigned (shr)
    return (state(ptr).owned[bit>>6]>>(bit&63))&1;
}

// @func 0x00033d60
bool sub_0033d60(void* ptr)
{
    return sub_0033d40(ptr,sub_0033c20(ptr,0x7ceb778));
}

// @func 0x00033f10
Unk_0033f90 sub_0033f10(void* ptr,U32 id)
{
    return sub_0033f90(ptr,sub_0033c20(ptr,id));
}

// @func 0x00033f90
Unk_0033f90 sub_0033f90(void* ptr,void* p)
{
    if (!p) return {};
    Item& it=*(Item*)p;
    bool selectable=it.category!=5;
    bool selected=false,blocked=false;
    if (it.category==6) selected=state(ptr).preset==it.id;
    else if (selectable) {
        selected=sub_0033b60(ptr,p)==it.value;
        blocked=!GetPlayer(0)||sub_0a7f180((Process*)GetPlayer(0),0x4f875693);
    }
    bool enough=g_15686f0.field_180>=it.price;
    bool owned=sub_0033d40(ptr,p);
    bool allowed=sub_0033e00(ptr,it.rule);
    bool equip=owned&&selectable&&!blocked&&allowed&&!selected;
    bool remove=selected&&selectable&&!blocked;
    return {U64(owned)|(U64(allowed&&!owned&&enough)<<8)|(U64(enough)<<16)|
            (U64(!allowed)<<24)|(U64(selectable)<<32)|(U64(selected)<<40)|
            (U64(equip)<<48)|(U64(remove)<<56),U8(blocked)};
}

// @func 0x00034190
bool sub_0034190(void* ptr,void* p)
{
    State& s=state(ptr);
    if (s.changing) return false;
    s.changing=((Item*)p)->id;
    s.changed=false;
    sub_0033ba0(ptr,p);
    save();
    s.changing=0;
    s.changed=false;
    return true;
}

// @func 0x000342c0
bool sub_00342c0(void* ptr,void* p)
{
    State& s=state(ptr);
    if (s.buying) return false;
    Item& it=*(Item*)p;
    s.buying=it.id;
    s.bought=false;
    I32& points=g_15686f0.field_180;
    points-=it.price;
    if (points<0) points=0;
    const U64 bit=it.bit;
    s.owned[bit>>6]|=U64(1)<<(bit&63);
    save();
    s.buying=0;
    s.bought=true;
    return true;
}


// @func 0x00034370
void sub_0034370(void* ptr,U32 id,bool enable)
{
    if (enable) {
        sub_0034370(ptr,0xaa141098,false);
        sub_0034370(ptr,0x76cdee8,false);
        sub_0034370(ptr,0x22a1e8b2,false);
        sub_0034370(ptr,0x51023ccb,false);
    }
    const I32 duration=0xf731400;
    auto scalar=[&](void* addr,float value) {
        if (enable) sub_0bca690(id,(float*)addr,&value,240,&duration,1.f);
        else sub_0bcb440(id,(float*)addr);
    };
    auto integer=[&](void* addr,I32 value) {
        if (enable) sub_0bca5c0(id,(I32*)addr,&value,240,&duration,1.f);
        else sub_0bcb380(id,(I32*)addr);
    };
    auto flag=[&](U8* addr,U8 value) { sub_0bca420(id,addr,&value,240,&duration,1.f); };
    switch (id) {
    case 0xaa141098:
        scalar(g_1512ac8+0xc88,1.f);
        break;
    case 0x76cdee8:
        scalar(g_1a85e50+0xc70,1.f);
        scalar(g_1a85e50+0xc74,0.5f);
        scalar(g_1a85e50+0xc78,0.2f);
        scalar(g_1a85e50+0xc88,1.f);
        integer(g_1a85e50+0xdec,1);
        scalar(g_1a85e50+0xdf0,1.1f);
        scalar(g_1a85e50+0xdf4,0.07f);
        integer(g_1a85e50+0xdf8,1);
        integer(g_1a85e50+0xdfc,1);
        break;
    case 0x22a1e8b2:
        scalar(g_1a85e50+0xc70,1.f);
        scalar(g_1a85e50+0xc74,1.f);
        scalar(g_1a85e50+0xc78,0.5f);
        scalar(g_1a85e50+0xc7c,0.f);
        scalar(g_1a85e50+0xc80,0.f);
        scalar(g_1a85e50+0xc84,0.f);
        scalar(g_1a85e50+0xc10,1.f);
        scalar(g_1a85e50+0xc14,1.f);
        scalar(g_1a85e50+0xc18,1.f);
        scalar(g_1a85e50+0xc20,-0.01f);
        scalar(g_1a85e50+0xc24,0.f);
        scalar(g_1a85e50+0xc28,-0.04f);
        scalar(g_1a85e50+0xc40,0.f);
        scalar(g_1a85e50+0xc44,0.f);
        scalar(g_1a85e50+0xc48,0.f);
        scalar(g_1a85e50+0xc30,0.f);
        scalar(g_1a85e50+0xc34,0.f);
        scalar(g_1a85e50+0xc38,0.f);
        scalar(&g_1518560,1.f);
        scalar(&g_1518564,1.f);
        scalar(&g_1518568,1.f);
        scalar(g_1a85e50+0xbe0,1.2f);
        scalar(g_1a85e50+0xbe4,1.1f);
        scalar(g_1a85e50+0xbe8,0.f);
        scalar(g_1a85e50+0xbec,1.1f);
        scalar(g_1a85e50+0xbf0,0.5f);
        scalar(g_1a85e50+0xbf4,1.7f);
        scalar(g_1a85e50+0xbf8,0.f);
        scalar(g_1a85e50+0xbfc,1.5f);
        scalar(g_1a85e50+0xc88,0.25f);
        if (!enable) g_1518560=g_1518564=g_1518568=1.f;
        break;
    case 0x51023ccb:
        if (enable) {
                scalar(g_1a85e50+0xc,0.f);
                scalar(g_1a85e50+0x104,0.55f);
                scalar(g_1a85e50+0x108,0.6f);
                scalar(g_1a85e50+0x154,0.6f);
                flag(g_1a85e50+0x217,0);
                scalar(g_1a85e50+0x480,1.f);
                scalar(g_1a85e50+0x484,1.f);
                scalar(g_1a85e50+0x488,1.f);
                scalar(g_1a85e50+0x4f0,1.f);
                scalar(g_1a85e50+0x4f4,1.f);
                scalar(g_1a85e50+0x4f8,1.f);
                scalar(g_1a85e50+0x490,3.f);
                scalar(g_1a85e50+0x494,5e+01f);
                scalar(g_1a85e50+0x4a0,1.f);
                scalar(g_1a85e50+0x600,1.f);
                scalar(g_1a85e50+0x604,1.f);
                scalar(g_1a85e50+0x608,1.f);
                scalar(g_1a85e50+0x60c,0.f);
                scalar(g_1a85e50+0x634,0.f);
                scalar(g_1a85e50+0x7e0,1.f);
                scalar(g_1a85e50+0x7e4,1.f);
                scalar(g_1a85e50+0x7e8,1.f);
                scalar(g_1a85e50+0x850,1.f);
                scalar(g_1a85e50+0x854,1.f);
                scalar(g_1a85e50+0x858,1.f);
                scalar(g_1a85e50+0x7fc,9e+03f);
                scalar(g_1a85e50+0x800,2.f);
                scalar(g_1a85e50+0xafc,0.62f);
                scalar(g_1a85e50+0xb10,0.2f);
                scalar(g_1a85e50+0xb30,0.f);
                scalar(g_1a85e50+0xccc,0.f);
                scalar(g_1a85e50+0xd94,0.f);
                scalar(g_1a85e50+0x1034,0.5f);
                scalar(g_1a85e50+0x108c,0.f);
                scalar(g_1a85e50+0x1090,0.f);
                scalar(g_1a85e50+0x1094,0.f);
                scalar(g_1a85e50+0xbe0,0.f);
                scalar(g_1a85e50+0xbe4,1.1f);
                scalar(g_1a85e50+0xbe8,0.f);
                scalar(g_1a85e50+0xbec,1.1f);
                scalar(g_1a85e50+0xbf0,0.f);
                scalar(g_1a85e50+0xbf4,1.7f);
                scalar(g_1a85e50+0xbf8,0.f);
                scalar(g_1a85e50+0xbfc,2.f);
                scalar(g_1a85e50+0xc90,1.f);
                scalar(g_1a85e50+0x49c,3e+02f);
                scalar(g_1a85e50+0x4a8,0.f);
                scalar(g_1a85e50+0x4e8,0.f);
        } else {
                sub_0bcb440(id,(float*)(g_1a85e50+0x480));
                sub_0bcb440(id,(float*)(g_1a85e50+0xc));
                sub_0bcb380(id,(I32*)(g_1a85e50+0x30));
                sub_0bcb440(id,(float*)(g_1a85e50+0x104));
                sub_0bcb440(id,(float*)(g_1a85e50+0x108));
                sub_0bcb440(id,(float*)(g_1a85e50+0x154));
                sub_0bcb200(id,g_1a85e50+0x217);
                sub_0bcb440(id,(float*)(g_1a85e50+0x480));
                sub_0bcb440(id,(float*)(g_1a85e50+0x484));
                sub_0bcb440(id,(float*)(g_1a85e50+0x488));
                sub_0bcb440(id,(float*)(g_1a85e50+0x490));
                sub_0bcb440(id,(float*)(g_1a85e50+0x494));
                sub_0bcb440(id,(float*)(g_1a85e50+0x4a0));
                sub_0bcb440(id,(float*)(g_1a85e50+0x4f0));
                sub_0bcb440(id,(float*)(g_1a85e50+0x4f4));
                sub_0bcb440(id,(float*)(g_1a85e50+0x4f8));
                sub_0bcb440(id,(float*)(g_1a85e50+0x600));
                sub_0bcb440(id,(float*)(g_1a85e50+0x604));
                sub_0bcb440(id,(float*)(g_1a85e50+0x608));
                sub_0bcb440(id,(float*)(g_1a85e50+0x60c));
                sub_0bcb440(id,(float*)(g_1a85e50+0x634));
                sub_0bcb440(id,(float*)(g_1a85e50+0x7e0));
                sub_0bcb440(id,(float*)(g_1a85e50+0x7e4));
                sub_0bcb440(id,(float*)(g_1a85e50+0x7e8));
                sub_0bcb440(id,(float*)(g_1a85e50+0x850));
                sub_0bcb440(id,(float*)(g_1a85e50+0x854));
                sub_0bcb440(id,(float*)(g_1a85e50+0x858));
                sub_0bcb440(id,(float*)(g_1a85e50+0x7fc));
                sub_0bcb440(id,(float*)(g_1a85e50+0x800));
                sub_0bcb440(id,(float*)(g_1a85e50+0xafc));
                sub_0bcb440(id,(float*)(g_1a85e50+0xb10));
                sub_0bcb440(id,(float*)(g_1a85e50+0xb30));
                sub_0bcb440(id,(float*)(g_1a85e50+0xccc));
                sub_0bcb440(id,(float*)(g_1a85e50+0xd94));
                sub_0bcb440(id,(float*)(g_1a85e50+0x1034));
                sub_0bcb440(id,(float*)(g_1a85e50+0x108c));
                sub_0bcb440(id,(float*)(g_1a85e50+0x1090));
                sub_0bcb440(id,(float*)(g_1a85e50+0x1094));
                sub_0bcb440(id,(float*)(g_1a85e50+0x10d0));
                sub_0bcb440(id,(float*)(g_1a85e50+0xbe0));
                sub_0bcb440(id,(float*)(g_1a85e50+0xbe4));
                sub_0bcb440(id,(float*)(g_1a85e50+0xbe8));
                sub_0bcb440(id,(float*)(g_1a85e50+0xbec));
                sub_0bcb440(id,(float*)(g_1a85e50+0xbf0));
                sub_0bcb440(id,(float*)(g_1a85e50+0xbf4));
                sub_0bcb440(id,(float*)(g_1a85e50+0xbf8));
                sub_0bcb440(id,(float*)(g_1a85e50+0xbfc));
                sub_0bcb440(id,(float*)(g_1a85e50+0xc90));
                sub_0bcb440(id,(float*)(g_1a85e50+0x49c));
                sub_0bcb440(id,(float*)(g_1a85e50+0x4a8));
                sub_0bcb440(id,(float*)(g_1a85e50+0x4e8));
        }
        break;
    }
    if (enable) state(ptr).preset=id;
    else if (state(ptr).preset==id) state(ptr).preset=0;
}

// @func 0x00036060
void sub_0036060(void* ptr)
{
    sub_0034370(ptr,state(ptr).preset,false);
    state(ptr).preset=0;
}

// @func 0x00036090
void sub_0036090(void* ptr)
{
    U32 id=state(ptr).preset;
    if (id) {
        sub_0034370(ptr,id,false);
        state(ptr).preset=id;
    }
}

// @func 0x000360c0
void sub_00360c0(void* ptr)
{
    if (state(ptr).preset) sub_0034370(ptr,state(ptr).preset,true);
}
