// TU 78. Difficulty settings and task-gated HUD messages. Layout from
// 0x726e0 and 0x732c0. Threshold meanings inferred from stats and HUD calls.
#include "unk/game-interactable.h"
#include "unk/gamelib-tasks.h"
#include "unk/startup.h"

using Difficulty=Unk_15198f8;
Difficulty g_15198f8;
extern void* const g_147bdc8[];
extern U8 g_15d5d40[],g_15dee08[],g_15eed78[];
struct Unk_GameHud;
extern Unk_GameHud g_15ff120[];
void sub_0610d90(Unk_GameHud*,void*,void*,bool);
void* sub_03ee260(void*);
I32 sub_03f8dc0(void*);
I32 sub_04f4bd0(void*,I32,U32,I32);
bool sub_04f4990(void*,I32*,U32);
const void* LookupPointer(U32);
float sub_0c6f700();

namespace {
template<class T> T read(const void* p,int n) {return *(const T*)((const U8*)p+n);}
I32 now() {return read<I32>(read<void*>(GetContextProcess(),0xb0),0x10);}
void bump(U32 id) {sub_04f4bd0(g_15eed78,1,id,0);}
const I32 never=0x70000000;
struct Settings {
    float timers[3];
    U32 gate;
    float before,after;
    I32 limit;
};
const Settings* settings() {return (const Settings*)LookupPointer(0x70ef29a0);}
void decrement(float& t,float delta)
{
    if(t>0.f) {const float left=t-delta; t=0.f>left?0.f:left;}
}
}

// @func 0x000726e0
void sub_00726e0(Difficulty* d)
{
    d->table=g_147bdc8+2;
    d->count=0;
    d->active=false;
    d->field_d=false;
    for(auto& f:d->frames) f=never;
    d->field_20=I32(0xc0000000);
    d->m_24=I32(0xc0000000);
    d->field_28=I32(0xc0000000);
    d->field_2c=I32(0xc0000000);
    d->field_30=I32(0xc0000000);
    d->unlocked=0;
    d->group=0;
    d->item=0;
    d->overrideGroup=0;
    d->overrideItem=0;
    d->timers[0]=120;
    d->timers[1]=180;
    d->timers[2]=60;
    d->elapsed=__FLT_MAX__;
    d->task=0;
    d->field_5c=0;
    d->allowed=true;
    d->crafted=false;
    d->overrideActive=false;
    d->restricted=false;
    __builtin_memset(d->shown,0,256);
}

// @func 0x000727a0
void sub_00727a0(Difficulty* d)
{
    I32 level=d->sub_00727f0();
    ((U8*)g_156a488)[0x2ecd]=level>3;
}

// @func 0x000727f0
I32 Unk_15198f8::sub_00727f0()
{
    return g_15dee08[0x32]?sub_03f8dc0(g_15d5d40):read<I32>(g_156a488,0x2f30);
}

// @func 0x00072820
void sub_0072820() {} // ret

// @func 0x00072830
const U8* Unk_15198f8::sub_0072830()
{
    // A switch over the level, lowered to a table with the level-2 id as default [V 0x72860].
    U32 id;
    switch (sub_00727f0()) {
    case 0: id=0x68b35c58; break;
    case 1: id=0x017e4c07; break;
    case 3: id=0x35d5ce9e; break;
    case 4: id=0xfeb28300; break;
    case 5: id=0x783ba44a; break;
    default: id=0x37bea42b; break;
    }
    return (const U8*)LookupPointer(id);
}

// @func 0x00072880
float sub_0072880(const void*,const void* v) {return v?read<float>(v,8):0;}

// @func 0x00072890
void sub_0072890(Difficulty* d)
{
    I32 old=d->count++;
    auto cfg=d->sub_0072830();
    if(!cfg) return;
    auto crossed=[&](int n) {
        I32 threshold=read<I32>(cfg,n);
        return threshold>0 && old<threshold && d->count>=threshold;
    };
    if(crossed(4) && !d->active) {
        d->active=true;
        d->frames[0]=read<float>(cfg,0x68)>0?now():never;
        d->frames[1]=read<float>(cfg,0x6c)>0?now():never;
        bump(0x153ea3ab);
    }
    if(crossed(8)) {
        d->active=true;
        // +0x70 is read again after now() [V 0x729dc].
        d->frames[2]=read<float>(cfg,0x70)>0?now()+I32(read<float>(cfg,0x70)*sub_0c6f700()*300):never;
        bump(0x187d8572);
        if(d->sub_00727f0()<=1) d->frames[3]=now()+900;
    }
    if(crossed(12)) {
        d->frames[3]=now()+900;
        bump(0x1cbc98c5);
    }
}

// @func 0x00072ad0
void sub_0072ad0(Difficulty* d)
{
    d->active=false;
    d->field_d=false;
    for(auto& f:d->frames) f=never;
    d->count=0;
}
static void resetFrame(Difficulty* d,int index)
{
    if(auto cfg=d->sub_0072830()) {
        // The time is read again after now() [V 0x72b61].
        d->frames[index]=read<float>(cfg,0x68+4*index)>0?now()+I32(read<float>(cfg,0x68+4*index)*300):never;
    }
}

// @func 0x00072af0
void sub_0072af0(Difficulty* d) {resetFrame(d,0);}

// @func 0x00072b90
void sub_0072b90(Difficulty* d) {resetFrame(d,1);}

// @func 0x00072c30
void sub_0072c30(Difficulty* d) {resetFrame(d,2);}

// @func 0x00072cd0
void sub_0072cd0(Difficulty* d) {if(auto s=settings()) d->timers[0]=s->timers[0];}

// @func 0x00072d00
void sub_0072d00(Difficulty* d) {if(auto s=settings()) d->timers[1]=s->timers[1];}

// @func 0x00072d30
void sub_0072d30(Difficulty* d) {if(auto s=settings()) d->timers[2]=s->timers[2];}

// @func 0x00072d60
bool sub_0072d60()
{
    if(!g_15dee08[0x32]) return false;
    auto rules=sub_03ee260(g_15d5d40);
    return rules && read<U64>(rules,0x58) && sub_0c6f700()<0;
}

// @func 0x00072db0
void sub_0072db0(Difficulty* d,float dt) {decrement(d->timers[0],dt);}

// @func 0x00072dd0
void sub_0072dd0(Difficulty* d,float dt)
{
    d->elapsed+=dt;
    decrement(d->timers[1],dt);
    decrement(d->timers[2],dt);
}

// @func 0x00072e20
I32 sub_0072e20(U32 id)
{
    switch(id) {
    case 0x69605787:return 0;
    case 0x16a66ef3:return 1;
    case 0x9b322e40:return 2;
    case 0xe011bc34:return 3;
    case 0x1fb41046:return 4;
    case 0x8b0563c0:return 5;
    default:return 6;
    }
}

// @func 0x00072e80
I32 sub_0072e80(const Difficulty* d)
{
    auto cfg=const_cast<Difficulty*>(d)->sub_0072830();
    I32 tier=0;
    if(cfg)
        for(I32 i=1;i<=3;i++) {
            I32 n=read<I32>(cfg,4*i);
            if(n>0 && d->count>=n) tier=i;
        }
    return tier;
}
namespace {
struct Group { U32 task,category; I32 n; const void* entries; };
struct Groups {I32 n; const Group* data;};
struct Override { I32 n; const U32* ids; const U32* count; };
struct Overrides { I32 n; const Override* data; };
struct Gate {const U32* task; const U32* gate; bool* allowed;};
struct Visit {U32* count; const U32* task; const Groups* groups; U32* last;};
}

// @func 0x00073130
bool sub_0073130(void*,U32 id,void* context)
{
    auto& c=*(Gate*)context;
    bool* allowed=c.allowed;   // read once, before either test [V 0x73133]
    if(id==*c.task) {*allowed=false; return false;}
    if(id!=*c.gate) return true;
    *allowed=true;
    return false;
}

// @func 0x00073150
bool sub_0073150(void*,U32 id,void* context)
{
    auto& c=*(Visit*)context;
    U32 task=*c.task;
    if(id==c.groups->data[*c.count].task) {
        *c.last=id;
        if(++*c.count>=U32(c.groups->n)) return false;
    }
    return id!=task;
}

// @func 0x00072f20
void sub_0072f20(Difficulty* d,U32 task)
{
    auto cfg=settings();
    d->allowed=true;
    if(cfg && cfg->gate && cfg->gate!=task) {
        if(auto graph=sub_0834f10(&g_164a780_obj)) {
            d->allowed=false;
            Gate g={&task,&cfg->gate,&d->allowed};
            sub_0832fb0(graph,0xa4576adb,0x8bd6e756,sub_0073130,&g,false);
        }
    }
    d->overrideActive=false;
    if(auto overrides=(const Overrides*)LookupPointer(0x3c59783c)) {
        for(I32 i=0;i<overrides->n;i++) {
            auto& o=overrides->data[i];
            for(I32 j=0;j<o.n;j++) if(o.ids[j]==task) {
                d->task=task;
                d->overrideActive=true;
                d->overrideGroup=i;
                d->overrideItem=0;
                return;
            }
        }
    }
    auto groups=(const Groups*)LookupPointer(0x39459791);
    U32 old=d->unlocked;
    d->unlocked=0;
    d->task=0;
    auto graph=sub_0834f10(&g_164a780_obj);
    if(graph && groups->n>0) {
        Visit visit={&d->unlocked,&task,groups,&d->task};
        sub_0832fb0(graph,0xa4576adb,0x8bd6e756,sub_0073150,&visit,false);
    }
    if(old!=d->unlocked) {
        d->group=d->unlocked?d->unlocked-1:0;
        if(d->unlocked) d->restricted=groups->data[d->group].category!=0;
        d->item=0;
    }
}

// @func 0x00073190
bool Unk_15198f8::sub_0073190()
{
    auto cfg=settings();
    if(!cfg) return allowed!=0;
    I32 times=0;
    sub_04f4990(g_15eed78,&times,0x0aee329a);
    if(times<cfg->limit) {
        if(allowed) {
            if(!crafted && now()-m_24>I32(cfg->before*60*300)) return true;
            if(crafted && now()-m_24>I32(cfg->after*60*300)) return true;
        }
        return false;
    }
    return false;
}

// @func 0x00073280
void sub_0073280(Difficulty* d)
{
    d->crafted=true;
    d->m_24=now();
    bump(0x0aee329a);
}
// The three vector reductions in the original calculate the same flat
// offset by summing positive item counts for all preceding groups.
static U32 offset78(const Groups* groups,U32 index)
{
    U32 n=0;
    for(I32 i=0;i<groups->n && U32(i)<index;i++)
        if(groups->data[i].n>0) n+=groups->data[i].n;
    return n;
}

// @func 0x000732c0
void sub_00732c0(Difficulty* d)
{
    if(!d->unlocked && !d->overrideActive) return;
    if(d->overrideActive) {
        sub_0610d90(g_15ff120,(void*)(uintptr_t)d->overrideGroup,(void*)(uintptr_t)d->overrideItem,true);
        auto list=(const Overrides*)LookupPointer(0x3c59783c);
        auto n=list->data[d->overrideGroup].count;
        d->overrideItem=n && list->n>0?(d->overrideItem+1)%*n:0;
        return;
    }
    sub_0610d90(g_15ff120,(void*)(uintptr_t)d->group,(void*)(uintptr_t)d->item,false);
    auto groups=(const Groups*)LookupPointer(0x39459791);
    U32 start=offset78(groups,d->group);
    if(start+d->item<256) d->shown[start+d->item]=1;
    auto list=groups->data;
    for(U32 attempt=0;attempt<256;attempt++) {
        U32 last=d->unlocked-1;
        if(++d->item>=U32(list[d->group].n)) {
            d->item=0;
            for(U32 k=1;k<d->unlocked;k++) {
                U32 i=(d->group+d->unlocked-k)%d->unlocked;
                if(list[i].category==list[last].category || (!list[i].category && !d->restricted)) {
                    d->group=i;
                    start=offset78(groups,i);
                    break;
                }
            }
        }
        if(d->group==last && d->item==0) {
            if(d->restricted) {
                for(U32 k=1;k<d->unlocked;k++) {
                    U32 i=(d->group+d->unlocked-k)%d->unlocked;
                    if(!list[i].category) {
                        d->group=i;
                        start=offset78(groups,i);
                        break;
                    }
                }
                d->restricted=false;
            }
            if(d->group==last) {
                U32 base=0;
                for(U32 i=0;i<d->unlocked;i++) {
                    if(!list[i].category || list[i].category==list[last].category)
                        __builtin_memset(d->shown+base,0,list[i].n);
                    base+=list[i].n;
                }
            }
        }
        if(!d->shown[start+d->item]) return;
    }
}

// @func 0x00073f70
float sub_0073f70() {return 0;}

// @func 0x00073f80
float sub_0073f80() {return 0;}

// @func 0x00073f90
float sub_0073f90() {return 0;}
