// TU 33. ProcessLightningController and parent from type record at 0x39b20. Private layout inferred. Owner lead.
#include "unk/game-object.h"
#include "unk/corelib-memory.h"
#include "unk/ndlib-util.h"
#include "unk/anim-layer.h"
inline void* operator new(size_t,void* p) noexcept {return p;}
Unk_TypeRecord g_1568bd8;
Unk_StateRecord g_1568c68;
#include "unk/script.h"
#include "unk/region.h"
#include <string.h>
class Character;
Character* GetPlayer(I32);
struct Unk_EntityDbTable;
struct Unk_EntityDbValue;
Unk_EntityDbValue* sub_079ea80(const Unk_EntityDbTable*,StringId32);
StringId32 sub_079eba0(const Unk_EntityDbValue*,const StringId32*);
class RenderSettingProcess;
void sub_0bdec70(U32,RenderSettingProcess*);
void sub_0bd4360(I32,const void*,const void*,U32,void*,float);
U32 sub_0be0080(I32);
extern U8* g_1512ac8;
Unk_StateRecord g_1568c88;
class ProcessLightningController : public Process {
public:
    ~ProcessLightningController() override;
    class Active : public Unk_ProcessStateObj {
    public:
        ~Active() override;
        static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord*,void*);
        void Enter() override;
        void Exit() override;
        void Update() override;
    };
    void vf_58() override;
    class Off : public Unk_ProcessStateObj {
    public:
        ~Off() override;
        void Update() override;
        static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord*,void*);
    };
    I32 vf_60(Unk_ProcessSpawnInfo*) override;
    void vf_70() override;
    void vf_78(Unk_Event*) override;
    virtual void vf_180();
    U32 effect,source,modifier,overrideId;
    float target,current,rate;
    I32 index;
    alignas(16) U8 from[0x1110],to[0x1110];
    U8 pad[16];
};
static_assert(sizeof(ProcessLightningController)==0x2320,"factory allocation");

// @func 0x000393d0
void* sub_00393d0(void*,void* mem)
{
    if (!mem) mem=operator new(0x2320);
    return new(mem) ProcessLightningController;
}

// @func 0x00039490 sym=_ZN26ProcessLightningControllerD2Ev


// @func 0x000394d0 sym=_ZN26ProcessLightningControllerD0Ev
ProcessLightningController::~ProcessLightningController() { sub_0bdec70(index,(RenderSettingProcess*)this); }


// @func 0x00039410
Unk_ProcessStateObj* ProcessLightningController::Active::StateFactory(const Unk_StateRecord* record,void*)
{
    auto s=new Active;
    s->m_pRecord=record;
    return s;
}

// @func 0x00039750 sym=_ZN26ProcessLightningController6ActiveD2Ev


// @func 0x00039760 sym=_ZN26ProcessLightningController6ActiveD0Ev
ProcessLightningController::Active::~Active() {}


// @func 0x00039440
void ProcessLightningController::vf_58() { sub_0a802a0(this,&g_1568c68); }

// @func 0x00039450
Unk_ProcessStateObj* ProcessLightningController::Off::StateFactory(const Unk_StateRecord* record,void*)
{
    auto s=new Off;
    s->m_pRecord=record;
    return s;
}

// @func 0x00039480
void ProcessLightningController::vf_180() { sub_0a802a0(this,&g_1568c88); }

// @func 0x00039510
I32 ProcessLightningController::vf_60(Unk_ProcessSpawnInfo* raw)
{
    auto info=(Unk_SpawnInfo_14ed1f0*)raw;
    sub_0a7f3f0(this,info->sub_0a6ed30());
    auto read=[info](U32 key){
        U32 fallback=0xf19e22dc;
        auto table=*(Unk_EntityDbTable**)((U8*)info->field_58+0x68);
        auto v=sub_079ea80(table,key);
        return v ? sub_079eba0(v,&fallback) : fallback;
    };
    effect=read(0x9ec73b22);
    source=read(0x4907ce5c);
    modifier=read(0xfcdeaa5a);
    ChangeParentProcess(g_1769bb0.field_110);
    target=0;
    current=0;
    rate=0;
    index=info->field_80;
    overrideId=0;
    return Process::vf_60(raw);
}

// @func 0x00039640
void ProcessLightningController::vf_70() { vf_180(); }

// @func 0x00039650
void ProcessLightningController::vf_78(Unk_Event* event)
{
    if (event->m_message==0xe31ee130) { vf_180(); return; }
    if (event->m_message!=0xc0d3f504) { Process::vf_78(event); return; }
    auto read=[event](int i) {
        Unk_BoxedValue v;
        auto& param=event->m_numParams>i?event->m_params[i]:g_17697c0;
        sub_0becd80(Unk_AsBoxed(&v),Unk_AsBoxed(&param));
        return *(float*)&v.m_value;
    };
    float end=read(0),time=read(1);
    if (event->m_numParams==3) {
        overrideId=U32(event->m_params[2].m_value);
        current=0;
    } else overrideId=0;
    target=end;
    rate=(target-current)/__builtin_fmaxf(time,.01f);
    vf_58();
}
struct Unk_LightningSettings { U32 id; const Unk_ScriptLambda* apply; };
static const Unk_LightningSettings* lookupSettings(U32 key)
{
    auto v=sub_0bc4d50(key,0xfcdeaa5a,nullptr);
    return (const Unk_LightningSettings*)(v?v:sub_0bc4d50(key,0x4bd6aa97,nullptr));
}
static void applySettings(const Unk_LightningSettings* settings,void* copy)
{
    Unk_ScriptValue arg;
    arg.m_ptr=copy;
    if (settings->apply) EvalEx(settings->apply,1,&arg);
}

// @func 0x00039780
void ProcessLightningController::Active::Enter()
{
    auto p=(ProcessLightningController*)m_pOwner;
    auto preferred=LookupPointerOrDefault(p->source,nullptr);
    auto active=LookupPointerOrDefault(sub_0be0080(p->index),nullptr);
    alignas(16) U8 first[0x1110],second[0x1110];
    memcpy(first,g_1512ac8+p->index*0x1110,sizeof(first));
    if (!active) {
        auto settings=lookupSettings(sub_0be0080(p->index));
        if (settings) {
            if (auto preset=LookupPointerOrDefault(settings->id,nullptr)) {
                memcpy(first,preset,sizeof(first));
                applySettings(settings,first);
            }
        }
    }
    void* start=preferred?preferred:active?active:first;
    memcpy(p->from,p->overrideId?g_1512ac8+p->index*0x1110:start,sizeof(first));
    auto dest=LookupPointerOrDefault(p->overrideId?p->overrideId:p->effect,nullptr);
    auto settings=lookupSettings(p->overrideId?p->overrideId:p->modifier);
    if (settings) {
        memcpy(second,start,sizeof(second));
        applySettings(settings,second);
        memcpy(p->to,second,sizeof(second));
    } else if (dest) memcpy(p->to,dest,sizeof(second));
}

// @func 0x000399b0
void ProcessLightningController::Active::Exit()
{
    auto p=(ProcessLightningController*)m_pOwner;
    sub_0bdec70(p->index,(RenderSettingProcess*)p);
}

// @func 0x000399c0
void ProcessLightningController::Active::Update()
{
    if (GetProcessDeltaTime()==0) return;
    auto p=(ProcessLightningController*)m_pOwner;
    if (GetPlayer(0)) {
        Locator loc=((BoundFrame*)((U8*)GetPlayer(0)+0xd0))->GetLocatorWs();
        const Unk_ParamEntry* entry;
        auto pos=loc.m_pos;
        if (sub_07ff760(g_1647396,&entry,1,&pos,0xcde4b742,0xe5e708ab,.1f)) {
            p->target=0;
            p->rate=-1;
        }
    }
    p->current+=p->rate*GetProcessDeltaTime();
    if (p->rate>0 ? p->current>p->target : p->current<p->target) p->current=p->target;
    sub_0bd4360(p->index,p->from,p->to,11,p,p->current);
}

// @func 0x00039ae0 sym=_ZN26ProcessLightningController3OffD2Ev


// @func 0x00039af0 sym=_ZN26ProcessLightningController3OffD0Ev
ProcessLightningController::Off::~Off() {}

// @func 0x00039b10
void ProcessLightningController::Off::Update() {}

// @func 0x00039b20
void sub_0039b20()
{
    const char* name="ProcessLightningController";
    auto id=StringToStringId(name,true);
    auto parent=StringToStringId("Process",true);
    sub_0beb8e0(&g_1568bd8,(void*)name,id,sub_00393d0,0x10000,parent);
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1568bd8,g_1520448);
    sub_001b9a0(&g_1568c68,name,"Active",ProcessLightningController::Active::StateFactory,StringToStringId("Active",true),6);
    sub_001b9a0(&g_1568c88,name,"Off",ProcessLightningController::Off::StateFactory,StringToStringId("Off",true),6);
}
