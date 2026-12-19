// Original path absent. game/tasks from neighbour-interpolation
// TU 629, 0x064d6f0..0x064f603, 68 pending functions. Reconstructed by pending9.
// INFERRED field roles, external prototypes and class layouts unless noted.
#include "unk/task-presentation.h"
// Registration names at 0x64f330. TaskManager's inherited virtuals are
// shared with TU851. Keep explicit vptr stores for the five derived types.
U32 g_1600810;
static float g_1600814;
bool g_1600908;
static Unk_TaskNode* node(Process* p) { return at<Unk_TaskNode*>(p,0xc8); }
static Process* makeTask(void* storage,int size,void** table) {
    if (!storage) storage=operator new(size);
    sub_0a7d550(storage);
    at<U32>(storage,0xdc)=0;
    at<U32>(storage,0xec)=0;
    at<void**>(storage,0)=table+2;
    return (Process*)storage;
}
struct Links629 { Links629* next; Links629* prev; };
struct Element629 : Links629 { U32 field_10,field_14; };
struct Pool629 {
    Links629 active;
    Element629* memory;
    U32 capacity,pad;
    Links629 free;
};
static_assert(sizeof(Element629)==24 && sizeof(Pool629)==48,"pool layout");
static Unk_TypeRecord g_1600818;

// @func 0x0064d6f0
void* sub_064d6f0(void*,void* storage) {
    auto p=makeTask(storage,0x100,vt_14c8cd8);
    return p;
}

// @func 0x0064d9f0
void sub_064d9f0(Process* p) {
    at<void**>(p,0)=vt_14c8cd8+2;
    at<U8>(g_1524a70.field_00,0x2e9a)=1;
    sub_08383b0(p);
}

// @func 0x0064da20
void sub_064da20(Process* p) {
    sub_064d9f0(p);
    operator delete(p);
}
static Unk_StateRecord g_16008a8;
class Unk_WaitForBootLoad629 : public Unk_ProcessStateObj {
public:
    ~Unk_WaitForBootLoad629() override;
    I32 frame;
    void Enter() override;
    void Update() override;
};

// @func 0x0064e1e0 sym=_ZN22Unk_WaitForBootLoad629D2Ev


// @func 0x0064e1f0 sym=_ZN22Unk_WaitForBootLoad629D0Ev
Unk_WaitForBootLoad629::~Unk_WaitForBootLoad629() {}

// @func 0x0064d740
Unk_ProcessStateObj* sub_064d740(const Unk_StateRecord* record,void*) {
    auto state=new Unk_WaitForBootLoad629;
    state->m_pRecord=record;
    return state;
}

// @func 0x0064d770
void sub_064d770(Process* p) { sub_0a802a0(p,&g_16008a8); }
static Unk_StateRecord g_16008c8;
class Unk_ShowGameIntro629 : public Unk_ProcessStateObj {
public:
    ~Unk_ShowGameIntro629() override;
    float elapsed;
    I32 stage;
    bool skip,sound,shown;
    void Enter() override;
    void Exit() override;
    void Update() override;
};

// @func 0x0064e230 sym=_ZN20Unk_ShowGameIntro629D2Ev


// @func 0x0064e240 sym=_ZN20Unk_ShowGameIntro629D0Ev
Unk_ShowGameIntro629::~Unk_ShowGameIntro629() {}

// @func 0x0064d780
Unk_ProcessStateObj* sub_064d780(const Unk_StateRecord* record,void*) {
    auto state=new Unk_ShowGameIntro629;
    state->m_pRecord=record;
    return state;
}

// @func 0x0064d7b0
void sub_064d7b0(Process* p) { sub_0a802a0(p,&g_16008c8); }
static Unk_StateRecord g_16008e8;
class Unk_WarningScreens629 : public Unk_ProcessStateObj {
public:
    ~Unk_WarningScreens629() override;
    float elapsed;
    void Enter() override;
    void Exit() override;
    void Update() override;
};

// @func 0x0064e940 sym=_ZN21Unk_WarningScreens629D2Ev


// @func 0x0064e950 sym=_ZN21Unk_WarningScreens629D0Ev
Unk_WarningScreens629::~Unk_WarningScreens629() {}

// @func 0x0064d7c0
Unk_ProcessStateObj* sub_064d7c0(const Unk_StateRecord* record,void*) {
    auto state=new Unk_WarningScreens629;
    state->m_pRecord=record;
    return state;
}

// @func 0x0064d7f0
void sub_064d7f0(Process* p) { sub_0a802a0(p,&g_16008e8); }
static Unk_TypeRecord g_1600910;

// @func 0x0064d800
void* sub_064d800(void*,void* storage) {
    auto p=makeTask(storage,0x120,vt_14c8f10);
    at<Unk_ProcessHandle>(p,0xf8).m_pRec = nullptr;
    at<Unk_ProcessHandle>(p,0xf8).m_id = 0;
    return p;
}

// @func 0x0064dba0
void sub_064dba0(Process* p) {
    sub_08383b0(p);
}

// @func 0x0064dbb0
void sub_064dbb0(Process* p) {
    sub_064dba0(p);
    operator delete(p);
}
static Unk_StateRecord g_16009a0;
class Unk_Fail629 : public Unk_ProcessStateObj {
public:
    ~Unk_Fail629() override;
    I32 field_18;
    void Update() override;
};

// @func 0x0064eaf0 sym=_ZN11Unk_Fail629D2Ev


// @func 0x0064eb00 sym=_ZN11Unk_Fail629D0Ev
Unk_Fail629::~Unk_Fail629() {}

// @func 0x0064d870
Unk_ProcessStateObj* sub_064d870(const Unk_StateRecord* record,void*) {
    auto state=new Unk_Fail629;
    state->m_pRecord=record;
    return state;
}

// @func 0x0064d8a0
void sub_064d8a0(Process* p) { sub_0a802a0(p,&g_16009a0); }
static Unk_TypeRecord g_16009c0;

// @func 0x0064d8b0
void* sub_064d8b0(void*,void* storage) {
    auto p=makeTask(storage,0x100,vt_14c9258);
    return p;
}

// @func 0x0064eb70
void sub_064eb70(Process* p) {
    sub_08383b0(p);
}

// @func 0x0064eb80
void sub_064eb80(Process* p) {
    sub_064eb70(p);
    operator delete(p);
}
static Unk_TypeRecord g_1600a50;

// @func 0x0064d900
void* sub_064d900(void*,void* storage) {
    auto p=makeTask(storage,0x140,vt_14c9470);
    auto& pool=at<Pool629>(p,0xf8);
    pool.active.next=&pool.active;
    pool.active.prev=&pool.active;
    pool.memory=nullptr;
    pool.capacity=0;
    pool.free={};
    return p;
}

// @func 0x0064ec00
void sub_064ec00(Process* p) {
    at<void**>(p,0)=vt_14c9470+2;
    auto& memory=at<Pool629>(p,0xf8).memory;
    if (memory) { delete[] memory; memory=nullptr; }
    sub_08383b0(p);
}

// @func 0x0064ec50
void sub_064ec50(Process* p) {
    sub_064ec00(p);
    operator delete(p);
}
static Unk_TypeRecord g_1600ae0;

// @func 0x0064d990
void* sub_064d990(void*,void* storage) {
    auto p=makeTask(storage,0x100,vt_14c9688);
    at<I32>(p,0xf8)=0;
    return p;
}

// @func 0x0064f200
void sub_064f200(Process* p) {
    sub_08383b0(p);
}

// @func 0x0064f210
void sub_064f210(Process* p) {
    sub_064f200(p);
    operator delete(p);
}

// @func 0x0064f330
void sub_064f330() {
    g_1600810=0;
    {
        const char* name="TaskManagerMessageDialog";
        auto id=StringToStringId(name,true);
        sub_0beb8e0(&g_1600818,(void*)name,id,sub_064d6f0,0x10000,StringToStringId("TaskManager",true));
        __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1600818,g_1520448);
        sub_001b9a0(&g_16008a8,name,"WaitForBootLoad",sub_064d740,StringToStringId("WaitForBootLoad",true),6);
        sub_001b9a0(&g_16008c8,name,"ShowGameIntro",sub_064d780,StringToStringId("ShowGameIntro",true),6);
        sub_001b9a0(&g_16008e8,name,"WarningScreens",sub_064d7c0,StringToStringId("WarningScreens",true),6);
    }
    {
        const char* name="TaskManagerPlayMovie";
        auto id=StringToStringId(name,true);
        sub_0beb8e0(&g_1600910,(void*)name,id,sub_064d800,0x10000,StringToStringId("TaskManager",true));
        __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1600910,g_1520448);
        sub_001b9a0(&g_16009a0,name,"Fail",sub_064d870,StringToStringId("Fail",true),6);
    }
    {
        const char* name="TaskManagerPlayTask";
        auto id=StringToStringId(name,true);
        sub_0beb8e0(&g_16009c0,(void*)name,id,sub_064d8b0,0x10000,StringToStringId("TaskManager",true));
        __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_16009c0,g_1520448);
    }
    {
        const char* name="TaskManagerAi";
        auto id=StringToStringId(name,true);
        sub_0beb8e0(&g_1600a50,(void*)name,id,sub_064d900,0x10000,StringToStringId("TaskManager",true));
        __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1600a50,g_1520448);
    }
    {
        const char* name="TaskManagerTimer";
        auto id=StringToStringId(name,true);
        sub_0beb8e0(&g_1600ae0,(void*)name,id,sub_064d990,0x10000,StringToStringId("TaskManager",true));
        __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1600ae0,g_1520448);
    }
}

static void releaseTexture(Process* p) {
    auto& tex=at<Unk_LoadedTexture*>(p,0xf8);
    if (tex) {
        sub_0b04350(tex);
        tex=nullptr;
    }
}

// @func 0x0064da60
I32 sub_064da60(Process* p,void* info) {
    p->m_flags&=~0x20000u;
    Unk_ProcessHandle h={};
    if (p) h={p->m_pHandle,p->field_8c};   // the image tests p here, after the flag store [V 0x64da78]
    sub_0bc8260(150,h,1,1,3.402823466e38f);
    at<void*>(p,0xf8)=nullptr;
    return sub_0654080(p,info);
}

// @func 0x0064dac0
void sub_064dac0(Process* p) {
    if (vf<bool>(g_156a488,0x30)) vf<void>(p,0x188);
    else vf<void>(p,0x208);
}

// @func 0x0064db10
void sub_064db10(Process* p) {
    releaseTexture(p);
    p->Process::vf_158();
    Unk_ProcessFrames frames;  // Q14: as in sub_064f270, a frame-count object
    frames.m_value=600;
    sub_0bc8410(0,150,&frames.m_value,1,1.f);
}

// @func 0x0064db70
float sub_064db70(Process*) { return 0.f; }

// @func 0x0064db80
float sub_064db80(Process*) { return 0.f; }

// @func 0x0064db90
float sub_064db90(Process*) { return 0.f; }

// @func 0x0064dbd0
I32 sub_064dbd0(Process* p,void* info) {
    I32 code=sub_0654080(p,info);
    if (code>0) return code;
    // Q14: both values are selected before either store, as in the original (0x64dbe2).
    auto rec=p?p->m_pHandle:nullptr;
    U32 id=p?p->field_8c:0;
    g_164a9d8.m_pRec=rec;
    g_164a9d8.m_id=id;
    return 0;
}

// @func 0x0064dc20
void sub_064dc20(Process* p,Unk_Event* event) {
    if (at<U32>(event,0)==0xb217b1fa) { at<U8>(p,0x10a)=1; return; }
    sub_0838a40(p,event);
}
static void* movieData(U32 id) {
    return id?(void*)sub_0bc4d50(id,at<U32>(g_1524a70.field_00,0x2f94),nullptr):nullptr;
}

// @func 0x0064dc40
void sub_064dc40(Process* p) {
    vf<void>(p,0x1f0);
    if (g_1565b20) return;
    g_1600908=true;
    g_1525f88[16]=0;
    at<U16>(p,0x108)=0;
    at<U8>(p,0x10a)=0;
    U32 id=node(p)->m_pInfo->field_0c;
    auto data=movieData(id);
    if (!data || !at<void*>(data,8)) sub_0a7f2f0(p,"Missing Movie StringId");
    else {
        g_1525f88[17]=(at<U8>(data,0x1c)>>5)&1;
        at<U32>(g_1525f88,20)=U32(at<float>(data,0x28)*30);
        U8 setting=0;
        sub_0bc9f30(g_1a89184,&setting,1,p,1.f);
        if (g_1647990[7]) g_saveMgr.Request(3,g_1647abc,-1,0,0,-1,false);
        vf<void>(p,0x210);
        if (((Unk_MoviePlayer*)g_1520720)->sub_083aae0(id))
            vf<void>(g_1520720,0x10,id,0,0);
    }
    Process* script=nullptr;
    if (data && at<U32>(data,0x20))
        script=(Process*)sub_07762f0(&g_1642b90,at<U32>(data,0x20),nullptr,nullptr,false,0,nullptr);
    at<Unk_ProcessHandle>(p,0xf8)=script?Unk_ProcessHandle{script->m_pHandle,script->field_8c}:Unk_ProcessHandle{};
    sub_001fbe0();
}

// @func 0x0064de40
void sub_064de40(Process* p) {
    sub_0a44aa0(&at<Unk_Joypad>(g_156a480,0xe50),true,5);
    sub_0a44aa0(&at<Unk_Joypad>(g_156a480,0x1160),true,5);
    if (vf<bool>(g_1520720,0x38)) {
        I32 frames=300;
        if (!at<U8>(p,0x108) && sub_0a7ddf0(p,&frames)) vf<void>(p,0x210);
    } else {
        vf<void>(p,(node(p)->m_pInfo->field_08&2)?0x180:0x188);
    }
    vf<void>(p,0x1f0);
}

// @func 0x0064f2f0
bool sub_064f2f0(Unk_TaskNode* task,void* data) {
    auto flags=(bool*)data;
    if (task->m_pInfo->m_kind==0x195341cf) flags[0]=true;
    if (sub_0836e50(task)) flags[1]=true;
    return true;
}

// @func 0x0064df10
void sub_064df10(Process* p,U32 result) {
    g_1600908=false;
    vf<void>(p,0x210);
    auto h=at<Unk_ProcessHandle>(p,0xf8);
    sub_0a7f5b0(Unk_ProcessFromHandle(h.m_pRec,h.m_id));
    vf<void>(g_1520720,0x18,0);
    sub_0be03b0();
    if (auto info=node(p)->m_pInfo) {
        if (auto data=movieData(info->field_0c)) {
            U32 ms=U32(at<float>(data,0x24)*1000);
            sub_04f4bd0(g_15eed78,ms,0xc15fff75,0);
            at<U32>(g_156a488,0x3518)+=ms;
            for (int i=0x18;i<=0x20;i+=4) at<U32>(g_15eed2c,i)+=ms;
        }
    }
    if (result==0x2061c32f) {
        bool flags[2]={};
        sub_0836250(node(p),sub_064f2f0,flags,false);
        U8 value=0;
        I32 duration=75;
        auto addr=(U8*)g_1524a70.field_48+0x85261;
        if (flags[0]) sub_0bca420(0x74a88ee4,addr,&value,10,&duration,1.f);
        else if (!flags[1]) {
            sub_0bca9e0(addr,p);
            sub_0bccc20(true);
        }
        duration=30;
        sub_0bca420(0x36e9176,g_1a89184,&value,10,&duration,1.f);
    }
}

// @func 0x0064e130
float sub_064e130(Process*) { return 0.f; }

// @func 0x0064e140
float sub_064e140(Process*) { return 0.f; }

// @func 0x0064e150
float sub_064e150(Process*) { return 0.f; }

// @func 0x0064e160
void sub_064e160(Process* p) {
    sub_07a2da0(g_1524a70.field_48,6);
    U8 setting=0;
    sub_0bc9f30((U8*)g_1524a70.field_48+0x85261,&setting,1,p,1.f);
    sub_0816a00(0,nullptr,(const void*)sub_0816a00);
    sub_049c6d0(0);
    at<U8>(p,0x108)=1;
}

// @func 0x0064e210
void Unk_WaitForBootLoad629::Enter() { frame=0; }

// @func 0x0064e220
void Unk_WaitForBootLoad629::Update() { vf<void>(m_pOwner,0x210); }
static void want629(const char* name) {
    auto mgr=g_1524a70.field_40;   // read before the constructor [V 0x64e292]
    WantLoadInfo request(name);
    request.m_flags|=3;
    sub_0794650(mgr,&request);
}

// @func 0x0064e260
void Unk_ShowGameIntro629::Enter() {
    skip=sound=shown=false;
    elapsed=0;
    stage=0;
    want629("menu-scene");
}

// @func 0x0064e2c0
void Unk_ShowGameIntro629::Exit() { g_1525f88[16]=0; }

// @func 0x0064e830
bool sub_064e830(Process* p,const char* name,I32,I32,bool dds,bool) {
    releaseTexture(p);
    char path[256];
    // Both directory names are character arrays inside *g_156a488 (lea rdx,[rcx+0xd18] and
    // add rcx,0x1558 at 0x64e88e); the original formats with unbounded sprintf (0x64e8a4).
    sprintf(path,"%s/build/%s/boot1/%s.%s",(const char*)g_156a488+0xd18,
            (const char*)g_156a488+0x1558,name,dds?"dds":"tga");
    Unk_AllocContext ctx={0x2e};
    PushAllocator(&ctx,"",0,"");
    auto device=(Unk_GfxDevice*)sub_0b3a610();
    U32 type=14;
    auto tex=dds?sub_0b00920(g_1820740,device,&type,path,true):sub_0b00810(g_1820740,device,path,false,0);
    at<Unk_LoadedTexture*>(p,0xf8)=tex;
    PopAllocator();
    return tex!=nullptr;
}
static void display629(Process* p) {
    g_1525f88[16]=1;
    at<void*>(g_1525f88,0)=at<void*>(p,0xf8);
}
static int lang629() {
    auto index=at<U32>(&g_1a89630,0x6ac);
    return at<I32>(&g_1a89630,0x40*index+8);
}

// @func 0x0064e2d0
void Unk_ShowGameIntro629::Update() {
    auto p=m_pOwner;
    float dt=at<float>(g_156a480,0x138);
    if (!shown) g_1600814+=dt;
    auto level=sub_079f680(g_1524a70.field_48,0x2fe016e);
    if (!level || !sub_079bb70(level)) return;
    if (!sound) {
        alignas(16) U8 info[0x230];
        sub_07033f0(info,0xe88e0207,0);
        sub_0a80bb0((Unk_ProcessSpawnInfo*)info,nullptr);
        sound=true;
    }
    elapsed+=dt;
    if (elapsed>=2.5f && !shown) {
        auto region=at<I32>(product629(g_156a488),0x1b4);
        const char* fallback=region==2?"sce-presents-32-engeu":region==0?"sce-presents-32-jpn":
                             region==4?"sce-presents-32-chi":"sce-presents-32-eng";
        char local[64];
        auto lang=lang629();
        if (lang==0) snprintf(local,sizeof local,"%s",fallback);
        else if (lang==1) snprintf(local,sizeof local,"%s",region==1?"sce-presents-32-frena":"sce-presents-32-fre");
        else snprintf(local,sizeof local,"sce-presents-32-%s",
                      at<const char*>(&g_1a89630,at<U32>(&g_1a89630,0x6ac)*64+0x28));
        if (!sub_064e830(p,local,1920,1080,false,false))
            sub_064e830(p,fallback,1920,1080,false,false);
        display629(p);
        elapsed=0;
        shown=true;
        want629("menu");
    }
    if (!shown) return;
    if (g_saveMgr.sub_080b1c0(~0u) && !sub_0791870() &&
        ((at<U8>(g_156a480,0x900)|at<U8>(g_156a480,0xc10))&0x20)) skip=true;
    if (skip) {
        releaseTexture(p);
        g_1525f88[16]=0;
        stage=3;
        if (g_saveMgr.sub_080b130(1)!=1) vf<void>(p,0x188);
        return;
    }
    if (stage==3) {
        g_1525f88[16]=0;
        g_1519a60.SetEnabled(false);
        g_181a770[0x6df]=1;
        vf<void>(p,0x188);
        return;
    }
    if (elapsed<=6.5f) return;
    if (stage==2) {
        releaseTexture(p);
        at<void*>(g_1525f88,0)=nullptr;
        g_1525f88[16]=0;
        elapsed=0;
        vf<void>(p,0x188);
    } else if (stage==0 || stage==1) {
        releaseTexture(p);
        const char* name="ndi-logo-32";
        if (stage==1) {
            auto config=product629(g_156a488);
            auto lang=lang629();
            name=(at<U8>(config,0x1cc)&8)?"tlou-leftbehind-logo-32":
                at<U32>(config,0x1b4)==0?"tlou-logo-32-jap":lang==4||lang==16?"tlou-logo-32-spa":
                lang==14?"tlou-logo-32-rus":"tlou-logo-32-eng";
        }
        sub_064e830(p,name,1920,1080,false,false);
        display629(p);
        elapsed=0;
        ++stage;
    }
}

// @func 0x0064e970
void Unk_WarningScreens629::Enter() {
    if (at<U32>(product629(g_1524a70.field_00),0x1b4)==1) {
        auto lang=lang629();
        const char* name=lang==6||lang==17?"health-warning-us-i8-br":lang==4||lang==16?"health-warning-us-i8-es":
                         lang==1?"health-warning-us-i8-fr":"health-warning-us-i8-en";
        sub_064e830(m_pOwner,name,1920,1080,true,false);
        display629(m_pOwner);
    } else vf<void>(m_pOwner,0x210);
    elapsed=0;
}

// @func 0x0064eaa0
void Unk_WarningScreens629::Exit() { g_1525f88[16]=0; }

// @func 0x0064eab0
void Unk_WarningScreens629::Update() {
    // Q14: the owner is read before the timer update, as in the original (0x64eaba).
    auto owner=m_pOwner;
    elapsed+=at<float>(g_156a480,0x138);
    if (elapsed>10) vf<void>(owner,0x210);
}

// @func 0x0064eb20
void Unk_Fail629::Update() {
    if (auto rollback=sub_08364f0(node(m_pOwner),false)) {
        sub_0836c10(rollback);
        sub_0a7f5a0(m_pOwner);
    } else sub_0a7f2f0(m_pOwner,"Can't find game task rollback subnode\n");
}

// @func 0x0064eba0
void sub_064eba0(Process* p) {
    auto id=node(p)->m_pInfo->field_10;
    auto def=sub_0832ba0(sub_0834f10(g_164a780),id);
    if (def) sub_0833d40(def);
    else sub_0a7f2f0(p,"Can't find game task node %s","");
}
static void relocate629(Links629*& link,I64 delta,uintptr_t lo,uintptr_t hi) {
    char* q=(char*)link;
    if (q<(char*)hi && q>=(char*)lo && q) link=(Links629*)(q+delta);
}

static void relocateList629(Links629* root,I64 delta,uintptr_t lo,uintptr_t hi) {
    auto link=root->next;
    if (!link) return;
    while (link!=root) {
        auto cur=link;
        link=link->next;
        relocate629(cur->next,delta,lo,hi);
        relocate629(cur->prev,delta,lo,hi);
    }
    relocate629(root->next,delta,lo,hi);
    relocate629(root->prev,delta,lo,hi);
}

// @func 0x0064f0e0
void sub_064f0e0(Pool629* pool,I64 delta,uintptr_t lo,uintptr_t hi) {
    relocateList629(&pool->active,delta,lo,hi);
    relocateList629(&pool->free,delta,lo,hi);
    char* q=(char*)pool->memory;
    if (q<(char*)hi && q>=(char*)lo && q) pool->memory=(Element629*)(q+delta);
}

// @func 0x0064eca0
void sub_064eca0(Process* p,I64 delta,uintptr_t lo,uintptr_t hi) {
    sub_064f0e0(&at<Pool629>(p,0xf8),delta,lo,hi);
    p->Process::vf_10(delta,lo,hi);
}
static U32 eval629(Process* p,I32 init) {
    Unk_ScriptValue args[2];
    args[0].m_i64=init;
    args[1].m_ptr=p;
    return EvalEx(at<Unk_ScriptLambda*>(p,0x128),2,args).m_u32;
}

// @func 0x0064ece0
I32 sub_064ece0(Process* p,void* info) {
    I32 code=sub_0654080(p,info);
    if (code>0) return code;
    auto& pool=at<Pool629>(p,0xf8);
    pool.capacity=32;
    auto memory=new Element629[32];
    pool.memory=memory;
    for (U32 i=0;i<pool.capacity;++i) {
        memory[i].next=memory+i+1;
        memory[i].prev=i?memory+i-1:nullptr;
        memory[i].field_14=0;
    }
    auto last=memory+pool.capacity-1;
    memory->prev=pool.free.next;
    last->next=pool.free.next;
    pool.free.prev=last;
    pool.free.next=memory;
    pool.active.prev=pool.active.next=&pool.active;
    auto lambda=LookupPointerOrDefault(node(p)->m_pInfo->field_10,nullptr);
    if (lambda && at<U32>(lambda,-4)==0x9ed499e1) {
        auto previous=g_164a9e8;
        g_164a9e8.m_pRec=p->m_pHandle;   // +0x0c is not written
        g_164a9e8.m_id=p->field_8c;
        at<void*>(p,0x128)=lambda;
        eval629(p,1);
        g_164a9e8=previous;
    } else sub_0a7f2f0(p,"error");
    return 0;
}

// @func 0x0064f050
void sub_064f050(Process* p,Unk_Event* event) { sub_0838a40(p,event); }

// @func 0x0064f060
void sub_064f060(Process* p) {
    // Q14: tests written in the reverse of the image's compare order (0x17ee2ac8, 0x7af354b4,
    // 0x2061c32f); the ids are distinct, so the order does not change behaviour.
    U32 r=eval629(p,0);
    if (r==0x2061c32f) vf<void>(p,0x188);
    else if (r==0x7af354b4) sub_0a7f2f0(p,"error");
    else if (r==0x17ee2ac8) vf<void>(p,0x180);
    sub_0655e00(p);
}

// @func 0x0064f230
void sub_064f230(Process* p) {
    sub_0655b80(p);
    at<I32>(p,0xf8)=I32(at<float>(node(p)->m_pInfo,0x18)*300);
}

// @func 0x0064f270
void sub_064f270(Process* p) {
    sub_0655e00(p);
    // Q14: the frame count is a Unk_ProcessFrames object (its own 8-aligned slot in the image);
    // the callee is declared with its I32.
    Unk_ProcessFrames frames;
    frames.m_value=at<I32>(p,0xf8);
    if (sub_0a7ddf0(p,&frames.m_value)) {
        if (node(p)->m_pInfo->field_08&2) vf<void>(p,0x180);
        else vf<void>(p,0x188);
    }
}

// @func 0x0064f2d0
float sub_064f2d0(Process*) { return 0.f; }

// @func 0x0064f2e0
float sub_064f2e0(Process*) { return 0.f; }
