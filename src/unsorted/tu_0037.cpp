// TU 37. ProcessMenuCamera and parent from type record at 0x3e930. Private layout inferred. Owner lead.
#include "unk/game-object.h"
#include "unk/corelib-memory.h"
#include "unk/ndlib-util.h"
#include "unk/anim-layer.h"
inline void* operator new(size_t,void* p) noexcept {return p;}
Unk_TypeRecord g_1568e30;
Unk_StateRecord g_1568ec0;
#include "unk/game-net.h"
#include "unk/sce-net.h"
#include "unk/camera.h"
#include "unk/level.h"
#include "unk/ndlib-io.h"
#include "unk/startup.h"
#include "unk/render.h"
// Only this TU touches these (direct rip-relative access in the image).
static Unk_TypeRecord g_1568da0;
static U32 g_1568d98;
static bool g_1568d9c;
extern U8 g_181a770[],g_1590222,g_1565b20;
extern Unk_CameraConfig g_162d1a0;
extern void* vt_1476468[];
void sub_0a7d550(void*) __asm__("_ZN7ProcessC2Ev");
void sub_08383b0(void*);
I32 sub_0654080(Process*,void*);
void sub_0655e00(Process*);
void HavokClose(bool);
void sub_030ffa0(void*);
void sub_03100c0(void*,U32);
U32 sub_0317300(const void*);
void sub_03b5420();
void sub_0055570(void*,bool);
void sub_08e3200();
void sub_0a307a0(Unk_1568970*,U8*);
class RenderSettingProcess;
bool sub_0bbf0b0(U32,const Unk_AllocContext*);
void sub_0bbf160(U32);
void sub_0bdec70(U32,RenderSettingProcess*);
void sub_0bd2f10(U32,void*,U32,void*,float);
bool sub_0b0a0a0(const void*);
void* LookupPointerOrDefault(U32,void*);
void sub_0794bc0(Unk_LoadRegistry*,const char*,bool);
const WantLoadInfo* sub_0794840(const Unk_LoadRegistry*,U32);
bool sub_079a090(const Level*);
void sub_079e6f0(const Level*);
bool sub_078dba0(const char*);
bool sub_078dcf0(const char*);
class Unk_NdFrameState { public: void sub_09b3f50(bool); };
template<class T> static T& at37(void* p,int offset) { return *(T*)((U8*)p+offset); }
class ProcessMenuCamera : public Process {
public:
    ~ProcessMenuCamera() override;
    class Active : public Unk_ProcessStateObj {
    public:
        ~Active() override;
        static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord*,void*);
        Unk_ProcessHandle camera;
        void Enter() override;
        void Exit() override;
        void Update() override;
    };
    void vf_58() override;
    I32 vf_60(Unk_ProcessSpawnInfo*) override;
    float fov;
    alignas(16) Locator pose;
    U32 spawner;
};
static_assert(sizeof(ProcessMenuCamera)==0x100,"factory allocation");

// @func 0x0003de20
void* sub_003de20(void*,void* mem)
{
    if (!mem) mem=operator new(0x100);
    return new(mem) ProcessMenuCamera;
}

// @func 0x0003deb0 sym=_ZN17ProcessMenuCameraD2Ev


// @func 0x0003dec0 sym=_ZN17ProcessMenuCameraD0Ev
ProcessMenuCamera::~ProcessMenuCamera() {}


// @func 0x0003de60
Unk_ProcessStateObj* ProcessMenuCamera::Active::StateFactory(const Unk_StateRecord* record,void*)
{
    auto s=new Active;
    s->camera.m_pRec=nullptr;
    s->camera.m_id=0;  // The factory leaves the trailing padding alone.
    s->m_pRecord=record;
    return s;
}

// @func 0x0003e720 sym=_ZN17ProcessMenuCamera6ActiveD2Ev


// @func 0x0003e730 sym=_ZN17ProcessMenuCamera6ActiveD0Ev
ProcessMenuCamera::Active::~Active() {}


// @func 0x0003dea0
void ProcessMenuCamera::vf_58() { sub_0a802a0(this,&g_1568ec0); }

// @func 0x0003dee0
I32 ProcessMenuCamera::vf_60(Unk_ProcessSpawnInfo* info)
{
    at37<U8>(this,0x42)&=~2;
    pose=*(const Locator*)info->field_20;
    float def=75.0f;
    fov=((float(*)(void*,U32,const float*))(*(void***)info)[3])(info,0x6fbd6d25,&def);
    auto entity=at37<EntitySpawner*>(info,0x58);
    spawner=entity?entity->m_nameId:0;
    return Process::vf_60(info);
}

// @func 0x0003e750
void ProcessMenuCamera::Active::Enter()
{
    auto owner=(ProcessMenuCamera*)m_pOwner;
    // A kCameraFixed start request: the original zeroes the dword +0x50..+0x53 (0x3e7a1), so
    // field_51..field_53 are false; the base type would leave them uninitialised.
    Unk_CameraFixedStartInfo start;
    start.m_spawnerId=owner->spawner;
    start.m_fov=owner->fov;
    start.m_loc=owner->pose;
    start.field_50=true;
    const Unk_CameraConfig* config=&g_162d1a0;
    Unk_CameraBlend blend;
    blend.m_curve=2;
    auto c=(Process*)sub_0749c20(sub_0748060(0),&config,&blend,&start);
    camera.m_pRec=c?c->m_pHandle:nullptr;
    camera.m_id=c?c->field_8c:0;
    g_1568d9c=false;
}

static inline Unk_ProcessFrames Unk_ZeroFrames()
{
    Unk_ProcessFrames frames;
    frames.m_value=0;
    return frames;
}

// @func 0x0003e840
void ProcessMenuCamera::Active::Exit()
{
    if (auto c=(CameraControl*)Unk_ProcessFromHandle(camera.m_pRec,camera.m_id))
        c->vf_1c8(Unk_ZeroFrames(),2);   // Q14: frames built as an argument temporary (stored after the vtable load)
    g_1568d9c=true;
}

// @func 0x0003e8e0
void ProcessMenuCamera::Active::Update()
{
    float value=0.05f;
    I32 frames=20;
    sub_0bca690(0xec663650,(float*)(g_181a770+0x20),&value,10,&frames,1);
}
// TaskManagerMainMenu. Inherited TaskManager slots use the original table.

// @func 0x0003ddd0
void* sub_003ddd0(void*,void* mem)
{
    if (!mem) mem=::operator new(0x100);
    sub_0a7d550(mem);
    at37<U32>(mem,0xdc)=0;
    at37<U32>(mem,0xec)=0;
    *(void***)mem=vt_1476468+2;
    return mem;
}

// @func 0x0003df60
void sub_003df60(void* p) { sub_08383b0(p); }

// @func 0x0003df70
void sub_003df70(void* p) { sub_08383b0(p); ::operator delete(p); }

// @func 0x0003df90
I32 sub_003df90(Process* p,void* arg)
{
    I32 status=sub_0654080(p,arg);
    at37<U8*>(p,0xb0)=(U8*)g_156a480+0x120;
    return status;
}

// @func 0x0003dfc0
void sub_003dfc0(Process* p)
{
    HavokClose(false);
    sub_030ffa0(g_158d680);
    g_1568d9c=false;
    at37<float>(p,0xf8)=1;
    at37<I32>(p,0xfc)=5;
    ((Unk_NdFrameState*)g_156a480)->sub_09b3f50(false);
    sub_0055570(g_156a480,false);
    g_1565b20=0;
    if (at37<U8>(g_156a488,0x34c6)) {
        sub_03b5420();
        at37<U8>(g_156a488,0x34c6)=0;
    }
    Unk_AllocContext ctx={0x12};
    sub_0bbf0b0(0xdacab8c,&ctx);
    sub_0bbf0b0(0xf54510e7,&ctx);
}

// @func 0x0003e070
void sub_003e070(Process* p)
{
    sub_0655e00(p);
    HavokClose(false);
    auto registry=g_1524a70.field_40;
    if (auto want=sub_0794840(registry,0xd006e7b5)) ((U8*)want)[0xe]&=~2;
    auto level=sub_079f680(g_1524a70.field_48,0x2fe016e);
    bool loaded=level && sub_079bb70(level) && sub_079a090(level);
    if (loaded) sub_079e6f0(level);
    bool ready=sub_0b0a0a0(g_1820740);
    if (g_15dee08[0x32]) {
        at37<U16>(&g_179f820,4)=0;
    } else {
        U8 mode=g_158d680[0xd4d];
        if (auto want=sub_0794840(registry,0x2fe016e)) {
            auto& bits=((U8*)want)[0xe];
            bits=((bits&~3)|mode)^1;
        } else {
            WantLoadInfo info("menu-scene");
            auto& bits=at37<U8>(&info,0xe);
            bits=((bits&~1)|mode)^1;
            sub_0794650(registry,&info);
        }
        if (!loaded) {
            U8 on=1;
            sub_0bc9f30((U8*)g_1524a70.field_48+0x85261,&on,1,p,1);
            sub_0bc9f30((U8*)g_1524a70.field_48+0x85260,&on,1,p,1);
        }
    }
    auto& delay=at37<I32>(p,0xfc);
    auto& fade=at37<float>(p,0xf8);
    bool write=true;
    if (g_15dee08[0x32] || (loaded && !g_1568d9c)) {
        if (delay>0) --delay;
        if (!(delay<=0 && ready) && fade>=1.0f) fade=1;
        else if (fade!=0) {
            fade-=at37<float>(at37<void*>(p,0xb0),0x18);
            if (fade<0) fade=0;
        } else write=false;
    } else fade=1;
    I32 frames=0;
    if (write) sub_0bc8410(0,0xe7,&frames,1,fade);
    if (g_181a770[0x473] && !g_15d5d40[0x6640]) {
        if (auto settings=LookupPointerOrDefault(0xf54510e7,nullptr)) sub_0bd2f10(0,settings,0xe6,p,1);
    } else sub_0bdec70(0,(RenderSettingProcess*)p);
    if (!g_1a92110.sub_0c0a7b0()) return;
    switch (sub_0317300(g_158d680)) {
    case 0x966f9777:
        if (!(sub_078dba0("mp-levels") && sub_078dcf0("mp")) && g_1590222) {
            g_1a92110.sub_0c0a900();
            return;
        }
        break;
    case 0xf05cd578: case 0xf06c1498: case 0x643cf66e: case 0x6b00b738:
    case 0x82d5c00b: case 0x830c115f: case 0x84c708cf: case 0xf4ad092f:
    case 0xf9ee2ff6: case 0xfd20eaf8: case 0xc7597732: case 0xca0bfac4:
    case 0xccbe94c3: case 0x23a0a3de: case 0x36af1006: case 0x3a37e7fc:
    case 0x89892d1c: case 0xbc98dc35: case 0xdbdb737: case 0x11fefb39:
    case 0x15413604: case 0xe7a97ff3: case 0xeaea592a: case 0xee2b449d:
    case 0x551d393b: case 0x5c717aad: case 0x5e3765a0: case 0x85bffff6:
    case 0x8669062b: case 0x8917d4ad: case 0xfd2f3241: case 0xfed3ab05:
    case 0x9a0fabd: case 0xe29a2554: case 0xe3686244: case 0xe42ba4f2:
    case 0x4a5433c4: case 0x4cdf9353: case 0x4f8b2d08: case 0xbe83a6ed:
    case 0xc1a1924b: case 0xc29291e5: case 0x15ac7631: case 0x1bba4de1:
    case 0x22d667c0: case 0xf08d9786: case 0xf48d0867: case 0x79c496d3:
    case 0x7a20df41: break;
    default: return;
    }
    sub_030fcc0(g_158d680,true);
}

// @func 0x0003e690
void sub_003e690(Process* p)
{
    sub_08e3200();
    at37<U32>(g_181a770,0x2c)=at37<U32>(g_181a770,0x28);
    sub_0a307a0(&g_1568970,0);
    sub_0a30870(&g_1568970,0);
    sub_03100c0(g_158d680,0);
    sub_0bbf160(0xdacab8c);
    sub_0bbf160(0xf54510e7);
    sub_0bdec70(0,(RenderSettingProcess*)p);
    sub_0794bc0(g_1524a70.field_40,"menu-scene",false);
}

// @func 0x0003e710
float sub_003e710() { return 0; }

// @func 0x0003e930
void sub_003e930()
{
    g_1568d98=0;
    static const char task[]="TaskManagerMainMenu";
    U32 taskId=StringToStringId(task,true);
    sub_0beb8e0(&g_1568da0,(void*)task,taskId,sub_003ddd0,0x10000,StringToStringId("TaskManager",true));
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1568da0,g_1520448);
    const char* name="ProcessMenuCamera";
    auto id=StringToStringId(name,true);
    auto parent=StringToStringId("Process",true);
    sub_0beb8e0(&g_1568e30,(void*)name,id,sub_003de20,0x10000,parent);
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1568e30,g_1520448);
    sub_001b9a0(&g_1568ec0,name,"Active",ProcessMenuCamera::Active::StateFactory,StringToStringId("Active",true),6);
}
