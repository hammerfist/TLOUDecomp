// Original path absent. game/tasks from string-content
// TU 625, 0x06471b0..0x0648838, 45 pending functions. Reconstructed by pending9.
// INFERRED field roles, external prototypes and class layouts unless noted.
#include "unk/task-resetter.h"
U32 g_1600478;
Unk_ProcessHandle g_1600480;
Unk_TypeRecord g_1600490;
Unk_StateRecord g_1600520;
Unk_StateRecord g_1600540;
Unk_StateRecord g_1600560;
Unk_StateRecord g_1600580;
Unk_StateRecord g_16005a0;
Unk_StateRecord g_16005c0;
class Resetter : public Process {
public:
    ~Resetter() override;
    I32 vf_60(Unk_ProcessSpawnInfo*) override;
    void vf_70() override;
    class WaitForPlayGo : public Unk_ProcessStateObj {
    public:
        ~WaitForPlayGo() override;
        void Enter() override; void Exit() override;
        void Update() override;
        const char* next; const char* world; I32 frame=0;
    };
    class WaitForLevels : public Unk_ProcessStateObj {
    public:
        ~WaitForLevels() override;
        void Enter() override; void Exit() override;
        void Update() override;
        float elapsed; I64 frames; I32 start=0;
    };
    class Reset : public Unk_ProcessStateObj {
    public:
        ~Reset() override;
        void OnEvent(Unk_Event*) override; void Enter() override;
        void Update() override;

    };
    class HoldOnBlack : public Unk_ProcessStateObj {
    public:
        ~HoldOnBlack() override;
        void Enter() override;
        void Update() override;
        I32 end=0;
    };
    class ErrorStart : public Unk_ProcessStateObj {
    public:
        ~ErrorStart() override;

        void Update() override;

    };
    class ErrorLevel : public Unk_ProcessStateObj {
    public:
        ~ErrorLevel() override;

        void Update() override;

    };
    virtual void vf_180();
    virtual void vf_188();
    virtual void vf_190();
    virtual void vf_198();
    virtual void vf_1a0();
    virtual void vf_1a8(const char*);
    bool popup;
    Unk_TaskNode* task;
    char failed[256];
    bool loading;
    void status(const char*);
    void sub_0648290();
};
static_assert(sizeof(Resetter)==0x1e0,"Resetter factory size");

// @func 0x006471f0
Unk_ProcessStateObj* sub_06471f0(const Unk_StateRecord* record,void*) {
    auto s=new Resetter::WaitForPlayGo;
    s->m_pRecord=record;
    return s;
}

// @func 0x00647680 sym=_ZN8Resetter13WaitForPlayGoD2Ev


// @func 0x00647690 sym=_ZN8Resetter13WaitForPlayGoD0Ev
Resetter::WaitForPlayGo::~WaitForPlayGo() {}

// @func 0x00647240
Unk_ProcessStateObj* sub_0647240(const Unk_StateRecord* record,void*) {
    auto s=new Resetter::WaitForLevels;
    s->m_pRecord=record;
    return s;
}

// @func 0x00647950 sym=_ZN8Resetter13WaitForLevelsD2Ev


// @func 0x00647960 sym=_ZN8Resetter13WaitForLevelsD0Ev
Resetter::WaitForLevels::~WaitForLevels() {}

// @func 0x00647290
Unk_ProcessStateObj* sub_0647290(const Unk_StateRecord* record,void*) {
    auto s=new Resetter::Reset;
    s->m_pRecord=record;
    return s;
}

// @func 0x00648090 sym=_ZN8Resetter5ResetD2Ev


// @func 0x006480a0 sym=_ZN8Resetter5ResetD0Ev
Resetter::Reset::~Reset() {}

// @func 0x006472d0
Unk_ProcessStateObj* sub_06472d0(const Unk_StateRecord* record,void*) {
    auto s=new Resetter::HoldOnBlack;
    s->m_pRecord=record;
    return s;
}

// @func 0x006483b0 sym=_ZN8Resetter11HoldOnBlackD2Ev


// @func 0x006483c0 sym=_ZN8Resetter11HoldOnBlackD0Ev
Resetter::HoldOnBlack::~HoldOnBlack() {}

// @func 0x00647320
Unk_ProcessStateObj* sub_0647320(const Unk_StateRecord* record,void*) {
    auto s=new Resetter::ErrorStart;
    s->m_pRecord=record;
    return s;
}

// @func 0x006484d0 sym=_ZN8Resetter10ErrorStartD2Ev


// @func 0x006484e0 sym=_ZN8Resetter10ErrorStartD0Ev
Resetter::ErrorStart::~ErrorStart() {}

// @func 0x00647360
Unk_ProcessStateObj* sub_0647360(const Unk_StateRecord* record,void*) {
    auto s=new Resetter::ErrorLevel;
    s->m_pRecord=record;
    return s;
}

// @func 0x00648590 sym=_ZN8Resetter10ErrorLevelD2Ev


// @func 0x006485a0 sym=_ZN8Resetter10ErrorLevelD0Ev
Resetter::ErrorLevel::~ErrorLevel() {}

// @func 0x006472c0
void Resetter::vf_180() { sub_0a802a0(this,&g_1600560); }

// @func 0x00647230
void Resetter::vf_188() { sub_0a802a0(this,&g_1600520); }

// @func 0x00647280
void Resetter::vf_190() { sub_0a802a0(this,&g_1600540); }

// @func 0x00647310
void Resetter::vf_198() { sub_0a802a0(this,&g_1600580); }

// @func 0x00647350
void Resetter::vf_1a0() { sub_0a802a0(this,&g_16005a0); }

// @func 0x006471b0
void* sub_06471b0(void*,void* memory) {
    if (!memory) memory=operator new(0x1e0);
    return new(memory) Resetter;
}

// @func 0x00648660
void sub_0648660() {
    g_1600478=0;
    g_1600480.m_pRec=nullptr;
    g_1600480.m_id=0;
    const char* name="Resetter";
    auto id=StringToStringId(name,true);
    sub_0beb8e0(&g_1600490,(void*)name,id,sub_06471b0,0x10000,StringToStringId("Process",true));
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1600490,g_1520448);
    sub_001b9a0(&g_1600520,name,"WaitForPlayGo",sub_06471f0,StringToStringId("WaitForPlayGo",true),6);
    sub_001b9a0(&g_1600540,name,"WaitForLevels",sub_0647240,StringToStringId("WaitForLevels",true),6);
    sub_001b9a0(&g_1600560,name,"Reset",sub_0647290,StringToStringId("Reset",true),6);
    sub_001b9a0(&g_1600580,name,"HoldOnBlack",sub_06472d0,StringToStringId("HoldOnBlack",true),6);
    sub_001b9a0(&g_16005a0,name,"ErrorStart",sub_0647320,StringToStringId("ErrorStart",true),6);
    sub_001b9a0(&g_16005c0,name,"ErrorLevel",sub_0647360,StringToStringId("ErrorLevel",true),6);
}

#include <math.h>

// @func 0x00647390
void Resetter::vf_1a8(const char* name) {
    snprintf(failed,sizeof failed,"%s",name);
    sub_0a802a0(this,&g_16005c0);
}

// @func 0x006473d0
bool sub_06473d0() {
    auto& h=g_1600480;
    if (!h.m_pRec) return false;
    if (!h.m_id) return false;
    auto p=h.m_pRec->m_pProcess;
    if (!p) return false;
    return p->field_8c==h.m_id;
}

// Two 0x48-byte clocks from +0x48 of g_156a480.
struct ClockPair625 { U8 pad[0x48]; struct Bytes { U8 bytes[0x48]; } clocks[2]; };

// @func 0x00647410 sym=_ZN8ResetterD2Ev


// @func 0x00647470 sym=_ZN8ResetterD0Ev
Resetter::~Resetter() {
    ((Clock*)&((ClockPair625*)g_156a480)->clocks[0])->sub_0a74da0();
    ((Clock*)&((ClockPair625*)g_156a480)->clocks[1])->sub_0a74da0();
    g_181a770[0x6df]=1;
}

// Handle to p, null for a null process.
static inline void setHandle625(Unk_ProcessHandle& h,Process* p) {
    auto rec=p?p->m_pHandle:nullptr;
    U32 id=p?p->field_8c:0;
    h.m_pRec=rec;
    h.m_id=id;
}
static inline void setting625(U8* setting,U8 value,Process* owner) { sub_0bc9f30(setting,&value,1,owner,1.f); }

// @func 0x006474d0
I32 Resetter::vf_60(Unk_ProcessSpawnInfo* spawn) {
    auto result=Process::vf_60(spawn);
    if (result>0) return result;
    failed[0]=0;
    loading=false;
    popup=false;
    task=at<Unk_TaskNode*>(spawn,0x28);
    field_b0=&at<Clock>(g_156a480,0x120);
    m_flags&=~0x20000u;
    ((Clock*)&((ClockPair625*)g_156a480)->clocks[0])->sub_0a74d90();
    ((Clock*)&((ClockPair625*)g_156a480)->clocks[1])->sub_0a74d90();
    setHandle625(g_1600480,this);
    g_180ca80=0;
    setting625(g_1a89184,0,this);
    setting625(g_1637a78,0,this);
    setting625((U8*)g_1524a70.field_48+0x85261,0,this);
    sub_0bccc20(true);
    if (sub_08360e0(task)) {
        g_1519a60.SetEnabled(true);
        loading=true;
        at<U32>(g_181a770,0x2c)=0;
        g_181a770[0x30]=1;
        g_181a770[0x6df]=0;
    }
    return 0;
}

// @func 0x00647660
void Resetter::vf_70() {
    if (task->field_20) vf_188();
    else vf_180();
}
static void hideLoading() {
    g_1519a60.SetEnabled(false);
    at<U32>(g_181a770,0x2c)=at<U32>(g_181a770,0x28);
    g_181a770[0x6df]=1;
    g_181a770[0x30]=0;
}
void Resetter::status(const char* text) {
    auto t=task;
    struct { char text[1024]; } message;   // Q14: a member array, not 16-byte aligned
    sub_037d320(message.text,"Resetter %s (%s-%s): %s",sub_0a7f210(this),at<const char*>(t->m_pDef,0),
                at<const char*>(t,0),text);
}

// @func 0x006476b0
void Resetter::WaitForPlayGo::Enter() {
    if (g_1524a70.field_10[0x32]) {
        next=nullptr;
        world="mp";
        sub_0790f00();
    } else {
        auto task=((Resetter*)m_pOwner)->task;   // the definition is re-read after the call [V 0x647703]
        next=sub_0833d90(task->m_pDef).m_string;
        world=task->m_pDef->field_10;
        if (world) SwitchToSPLevel(world,next);
        else sub_0791080();
    }
    frame=at<I32>(sub_0a74fc0(),16);
}

// @func 0x00647740
void Resetter::WaitForPlayGo::Exit() {
    auto r=(Resetter*)m_pOwner;
    sub_030ff20(g_158d680);
    r->popup=false;
    if (sub_0a7f2c0(r)!=0x64f6d86) hideLoading();
    sub_08353a0(at<void*>(r->task->m_pDef->m_pGraph,0x58),r->task);
}
static void keepAlive(Resetter* r) {
    sub_0bc8a70(0x98,r->m_pHandle,r->field_8c,true,1.f,3.402823466e38f);
}

// @func 0x006477c0
void Resetter::WaitForPlayGo::Update() {
    auto r=(Resetter*)m_pOwner;
    char text[1024];
    text[0]=0;
    keepAlive(r);
    U32 progress,eta;   // float bits
    sub_0791780(&progress,&eta);
    snprintf(text,sizeof text,"PlayGo waiting for %s (%0.2f%%) ... about %0.f:%02.f remaining\n",
             world,at<float>(&progress,0)*100,__builtin_floorf(at<float>(&eta,0)/60),__builtin_floorf(fmodf(at<float>(&eta,0),60)));
    if (!I32(sub_0791770())) r->vf_190();
    r->status(text);
    if (!r->popup && at<I32>(sub_0a74fc0(),16)-frame>=901 && I32(sub_0791770())>=5) {
        ((Resetter*)m_pOwner)->popup=true;
        sub_030e8b0(g_158d680,0x982fa784,0,1);
    }
}
static bool requestRegion(Unk_TaskNode* task,Level* level) {
    Unk_Mat44 mat;
    if (!sub_0835e00(&mat,sub_08360e0(task),level)) return false;
    Unk_WantLoadRec_7a6650 q;
    sub_07a6650(&q,(U64)&mat.row[3],(U64)task);
    sub_0793f50(g_1524a70.field_40,(Unk_LoadRegionQuery*)&q);
    return true;
}

// @func 0x00647980
void Resetter::WaitForLevels::Enter() {
    auto r=(Resetter*)m_pOwner;
    auto task=r->task;
    auto mgr=g_1524a70.field_48;
    auto level=sub_079f680(mgr,task->field_20);
    auto other=sub_079f680(mgr,sub_0836820(task));
    bool region=false;
    if (level && other) {
        if (sub_08360e0(task)) region=requestRegion(task,level);
        else r->vf_180();
    }
    if (!region) {
        if (!GetLevelDef(mgr,task->field_18,task->field_20)) {
            r->vf_1a8(task->field_18);
            return;
        }
        Unk_NameSet names={};
        sub_08356f0(g_164a780,&names,true);
        Unk_WantLoadList list;
        list.m_count=0;
        for (I32 i=0;i<names.m_count;++i) {
            WantLoadInfo entry(names.m_names[i]);
            entry.m_flags=(entry.m_flags&~1)|((names.m_bits[i>>6]>>(i&63))&1);
            list.m_entries[list.m_count++]=entry;
        }
        sub_0794210(g_1524a70.field_40,&list);
    }
    elapsed=0;
    frames=0;
}

// @func 0x00647bb0
void Resetter::WaitForLevels::Exit() {
    auto r=(Resetter*)m_pOwner;
    sub_030ff20(g_158d680);
    r->popup=false;
}
static I32 tick625() { return at<I32>(g_1524a70.field_18,0x130); }

// @func 0x00647be0
void Resetter::WaitForLevels::Update() {
    auto r=(Resetter*)m_pOwner;
    keepAlive(r);
    elapsed+=at<float>(g_156a480,0x138);
    if (elapsed>60) sub_0610d70(&g_15ff120);
    auto task=r->task;
    auto mgr=g_1524a70.field_48;
    Level* level=task->field_20?sub_079f680(mgr,task->field_20):nullptr;
    char text[1024]={};
    if (!level || at<I32>(level,0x30)!=8) {
        auto def=GetLevelDef(mgr,task->field_18,task->field_20);
        if (def) snprintf(text,sizeof text,"waiting for '%s'",at<const char*>(def,0));
    } else if (!sub_08360e0(task)) r->vf_180();
    else if (!requestRegion(task,level)) r->vf_1a0();
    else {
        Unk_NameSet names={};
        sub_0793270(g_1524a70.field_40,&names,true);
        auto name=sub_07a3600(mgr);
        if (!name && names.m_count) name=names.m_names[0];
        bool ready=sub_0a4c0d0(&g_1525260)<3 || (task->field_8a&0x20);
        if (names.m_count || !ready) {
            if (name) snprintf(text,sizeof text,"waiting for '%s'",name);
            else if (!ready) snprintf(text,sizeof text,"waiting for prefetch manager");
            else snprintf(text,sizeof text,"waiting for '%s'",(char*)level+0x34);
        } else {
            float timeout=at<U8>(g_156a488,0x2e3d)?20.f:10.f;
            if (!frames) start=tick625();
            ++frames;
            if (!sub_0b0a0b0(g_1820740) && !sub_0b0a110(g_1820740) && tick625()-start<I32(timeout*300)) {
                snprintf(text,sizeof text,"Streaming Textures %.2f/%.2f",(tick625()-start)/300.f,timeout);
            } else {
                bool done=sub_078e240();
                if (!done) {
                    float progress,eta;
                    sub_078ed70(&progress,&eta);
                    snprintf(text,sizeof text,"Copying localized audio from BD to HDD (%0.2f%%) ... about %0.f:%02.f remaining",
                             progress*100,__builtin_floorf(eta/60),__builtin_floorf(fmodf(eta,60)));
                    if (!(frames%120)) puts(text);
                    done=frames>=2400;
                }
                if (done) {
                    g_1525f88[16]=0;
                    r->vf_180();
                }
            }
        }
    }
    r->status(text);
}

// @func 0x006480c0
void Resetter::Reset::OnEvent(Unk_Event* event) {
    if (at<U32>(event,0)==0xc8887624) sub_0a7f5a0(m_pOwner);
    else m_pOwner->vf_78(event);
}

// @func 0x006480e0
void Resetter::Reset::Enter() {
    auto owner=m_pOwner;
    sub_0bca9e0((U8*)g_1524a70.field_48+0x85261,owner);
    sub_0bccc20(true);
}

// @func 0x00648110
void Resetter::Reset::Update() {
    auto r=(Resetter*)m_pOwner;
    char text[1024];
    text[0]=0;
    auto t=r->task;
    if ((t->m_scriptId && !sub_0bbf1b0(t->m_scriptId)) || sub_0bc0080()) {
        if (t->m_scriptId) snprintf(text,sizeof text,"waiting for '%s.bin'","");
        else snprintf(text,sizeof text,"waiting for ScriptManager");
    } else {
        Level* level=t->field_20?sub_079f680(g_1524a70.field_48,t->field_20):nullptr;
        if (level && !sub_079a090(level)) snprintf(text,sizeof text,"waiting for '%s' to spawn",(char*)level+0x34);
        else if (at<float>(((Resetter*)m_pOwner)->task,0x94)>0) ((Resetter*)m_pOwner)->vf_198();
        else ((Resetter*)m_pOwner)->sub_0648290();
    }
    r->status(text);
}

// @func 0x00648290
void Resetter::sub_0648290() {
    I32 frames=20;
    sub_0bc8aa0(0x96,&frames,true,1.f);
    sub_0736d50();
    if (sub_08360e0(task)?loading:(sub_031e110(task)&&g_1519a60.m_spawned)) hideLoading();
    if (auto link=sub_08360e0(task)) {
        if (auto spawner=sub_07a0730(g_1524a70.field_48,link->field_18)) {
            auto camera=sub_0748060(0);
            auto loc=sub_0795d20(spawner);
            sub_074a110(camera,&loc,false);
        }
    }
    sub_0837300(task,true);
    sub_0a7f5b0(this);
}

// @func 0x006483e0
void Resetter::HoldOnBlack::Enter() {
    end=I32(at<float>(((Resetter*)m_pOwner)->task,0x94)*300)+tick625();
}

// @func 0x00648420
void Resetter::HoldOnBlack::Update() {
    auto r=(Resetter*)m_pOwner;
    auto clock=g_1524a70.field_18;
    if (end>at<I32>(clock,0x130)) r->status("Hold on black");
    else {
        r->sub_0648290();
        r->status("Activating task");
    }
}

// @func 0x00648500
void Resetter::ErrorStart::Update() {
    auto r=(Resetter*)m_pOwner;
    sub_08360e0(r->task);
    char text[1024];
    text[0]=0;
    snprintf(text,sizeof text,"error: can't get load/camera/player spawner '%s' from task!!","");
    r->status(text);
}

// @func 0x006485c0
void Resetter::ErrorLevel::Update() {
    sub_08360e0(((Resetter*)m_pOwner)->task);
    char text[1024];
    text[0]=0;
    snprintf(text,sizeof text,"error loading level '%s'!!",((Resetter*)m_pOwner)->failed);
    ((Resetter*)m_pOwner)->status(text);
}
