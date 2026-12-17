#include "unk/ndlib-util.h"
// Reconstruction of TU 1 (0x24d0..0x7e8f, 32 functions).
// No source-path string is attributed to this TU.
// Frame jobs and GameLoop. Names from the registrations in 0x7c40.

#include <x86intrin.h>

#include "unk/startup.h"
void FrameSpawnerJob(uint64_t);

void sub_059e370();
void sub_05fc790();

// @func 0x00005a50
static void PlayerProbesJob(uint64_t)
{
    sub_059e370();
    sub_05fc790();
}

// @func 0x00007370
// Name evidence: main prints 'GameLoop() returned failure!' when this function
// returns > 0 (fifth step).  The name does not occur inside the function, and
// the function always returns 0.
int GameLoop(void)
{
    if (sub_09b32f0())
        return 0;

    g_1556118 = __rdtsc();

    Unk_AllocContext ctx;            // [rsp+0x40] (the slot is reused by 'desc' below)
    ctx.field_00 = 0;
    PushAllocator(&ctx, "", 0, "");  // both strings are the "" literal at 0x10894b5

    sub_0a30870(&g_1568970, (uint32_t)g_156a488->field_33e7);

    Unk_JobHandle *handle = 0;       // [rsp+0x38]
    Unk_JobDesc    desc;             // [rsp+0x40]
    desc.field_00 = &FrameSpawnerJob;
    desc.field_08 = 0;
    desc.field_10[0] = 0;
    desc.field_10[1] = 0;
    desc.field_10[2] = 0;
    desc.field_10[3] = 0;
    desc.field_10[4] = 0;
    desc.field_38 = 0;
    g_1555f10 = g_156a480->field_130;
    sub_0c6ad30(&desc, 1, &handle, "", 0, "", 3, 1);

    // Poll every 10 units (sub_0c823f0 multiplies by 1000 and tail-calls
    // sceKernelUsleep) until the job handle's field_20 becomes 0.
    do {
        sub_0c823f0(0xa);
    } while (handle->field_20 != 0);

    sub_0c6b090(handle, 0, 0);
    PopAllocator();
    return 0;
}

#include "unk/job.h"
#include "unk/game-ai.h"
#include "unk/game-player.h"
#include "unk/ndlib-io.h"
#include "unk/game-frame-state.h"
#include "unk/level.h"
#include "unk/region.h"
#include "unk/save.h"
#include "unk/ndphys.h"
#include "unk/state-script.h"
#include "unk/ndlib-water.h"
#include "unk/foreground.h"
#include "unk/sfx-process.h"
#include "unk/assert.h"
#include <stdio.h>
#include <stdarg.h>

extern Unk_JobNameRecord* g_1aa4758;
struct Unk_ExposureMapMgr;
extern Unk_ExposureMapMgr g_1678cb0;
void sub_0851810(Unk_ExposureMapMgr*);
void sub_0649d60();
void sub_00cbb10(Unk_NpcManager*);
void sub_00cdca0(Unk_NpcManager*);
void sub_00cf230(Unk_NpcManager*);
void sub_00cae20(Unk_NpcManager*);
void sub_00cd410(Unk_NpcManager*);
void UpdateFactionFacts();
void sub_0047da0();
void sub_00fda30(void*);
void sub_07c9d70(Unk_CharacterManager*);
void sub_04b0890();
void sub_03afd30();
void sub_05469d0(Character*);
void sub_09b9f00();
void sub_068d460();
void HavokStep();
bool sub_09b33b0();
static void GameLoopUpdate(uint64_t);
extern U8 g_1575e50[],g_1647397,g_1556120,g_1556121,g_1556122,g_1556123;
extern U8 g_153d900[],g_181a770[],g_172e520[],g_15560f0[];
extern Unk_ProcessHandle g_164a9e8;
extern float g_1518184;
bool sub_0835a10(void*,U32,U32);
void sub_07a2610(Unk_LevelMgr*,bool);

namespace loop1 {
template<class T> T& field(void* p,int off) { return *(T*)((U8*)p+off); }
template<class R> R call(void* p,int slot) { return (*(R(***)(void*))p)[slot/8](p); }
}
using namespace loop1;


// @func 0x000024d0
void sub_00024d0() {}

// @func 0x000024e0
static void NpcPostRenderUpdate(uint64_t)
{
    sub_0649d60();
    sub_0851810(&g_1678cb0);
    sub_00cbb10(sub_00d5900());
    Unk_NpcManagerAccessC access;
    sub_00cdca0(access.m_pMgr);
}

// @func 0x00002570
void sub_0002570(Unk_JobNameRecord* rec,const char* name,void (*fn)(uint64_t))
{
    rec->field_00=name;
    rec->field_08=fn;
    rec->field_10=g_1aa4758;
    g_1aa4758=rec;
}

// @func 0x00002590
static void NpcPostRenderUpdateAfterHavokStep(uint64_t)
{
    Unk_NpcManagerAccessC access;
    sub_00cf230(access.m_pMgr);
}

// @func 0x00002860
static void NpcManagerPostProcessUpdate(uint64_t)
{
    sub_00cae20(sub_00d5900());
    {
        Unk_NpcManagerAccessC access;
        sub_00cd410(access.m_pMgr);
    }
    UpdateFactionFacts();
}

// @func 0x000028e0
static void CharacterSetupLegIk(uint64_t)
{
    sub_07c9d70((Unk_CharacterManager*)g_1645d10);
}

// Region filter stored by GameInit. The actual result is returned in AL.

// @func 0x00002a80
bool sub_0002a80(Unk_Region* region)
{
    if (g_1647397&&!sub_0806ee0(region,0xd21293b8)) return false;
    if (g_1556120&&!sub_0806410(region,0x1a80878f)) return false;
    if (g_1556123&&!sub_0806410(region,0xd47b3261)&&!sub_0806410(region,0xd766d29f)) return false;
    char label[256];
    Unk_Vec4 center;
    if (g_1556121) {
        U32 a=0,b=0;
        bool first=sub_0805ff0(region,0xb03dbac2,&a);
        bool second=sub_0805ff0(region,0xcc2cd4bc,&b);
        if (!first&&!second) return false;
        if (sub_0806870(region,&center))
            snprintf(label,sizeof(label),"vox-region-general = %s\nvox-region-specific = %s","","");
    }
    if (g_1556122) {
        U32 search=0;
        if (!sub_0805ff0(region,0xbd6f16bf,&search)) return false;
        if (sub_0806870(region,&center)) snprintf(label,sizeof(label),"vox-region-search = %s","");
    }
    U8* audio=(U8*)&g_1622210;
    if (!(audio[0x1c0f]|audio[0x1c10])) return true;
    U32 id=0;
    bool a=sub_0805ff0(region,0x36cca78a,&id);
    bool b=sub_0805ff0(region,0xe601ddf1,&id);
    bool c=sub_0805ff0(region,0x12b1cfdb,&id);
    if (!(b&&c)&&audio[0x1c10]) return false;
    return c||a||!audio[0x1c0f];
}

// @func 0x00005480
static void UpdateRagdollsJob(uint64_t) { sub_0047da0(); }

// @func 0x000054e0
static void SimpleNpcManagerPreRenderUpdateJob(uint64_t) { sub_00fda30(g_1575e50); }

// @func 0x00005a60
static void FrameEndMiscJob(uint64_t)
{
    sub_04b0890();
    sub_03afd30();
    if (auto* p=Unk_ProcessFromHandle(g_164a9e8.m_pRec,g_164a9e8.m_id)) call<void>(p,0x1a8);
    if (auto* player=GetPlayer(0)) sub_05469d0(player);
    sub_09b9f00();
}

// @func 0x00005b10
static void LevelMgrPreUpdateJob(uint64_t)
{
    // g_15560f0 holds a pointer (mov at 0x5b3d); its byte +0x20 is passed as is (movzx).
    // The original also loads xmm0 = g_181a770[0x6df] ? 20.0f : 0.01f, which sub_07a2610 never
    // reads: a dead third argument that the callee's prototype here does not carry.
    sub_07a2610(g_1524a70.field_48,field<bool*>(g_15560f0,0)[0x20]);
}

// @func 0x00007280
void FrameSpawnerJob(uint64_t)
{
    while (!sub_09b32f0()) {
        auto& remaining=field<I64>(g_153d900,8);
        if (!g_153d900[16]) {
            remaining=-1;
            g_153d900[17]=0;
        } else if (remaining<0) remaining=5;
        else if (remaining>0) --remaining;
        else g_153d900[17]=1;
        sub_09b33b0();
        sub_0c6af50(GameLoopUpdate,nullptr,5,"",0,"");
        ++field<U64>(g_156a480,0x28);
        if (g_17152a6) sub_0c823f0(100);
        else sub_0c82400();
    }
}

// @func 0x00007830
void sub_0007830()
{
    auto check=[](U32 node,U32 value) { return sub_0835a10(g_164a780,node,value); };
    float& target=field<float>(g_181a770,0x390);
    if (check(0xd5e360ee,0x9b38a383)||check(0xd5e360ee,0xee10a0aa)) target=4.5f;
    else target=check(0xd5e360ee,0x9b7ceb91)?2.f:1.f;
    static float velocity=0;
    float& current=field<float>(g_181a770,0x38c);
    float dt=GetProcessDeltaTime(),omega=g_1518184,x=dt*omega;
    float decay=1/(1+x+x*(x*.48f)+x*(x*.235f)*x);
    float d=current-target,step=dt*(velocity+d*omega);
    velocity=(velocity-omega*step)*decay;
    current=target+(d+step)*decay;
    field<I32>(g_181a770,0x10c)=check(0x43108892,0x80cb2d8)?256:64;
    g_172e520[0x2828]=1;
    if (check(0x194ee0d9,0x8adc5e44)||check(0x194ee0d9,0x95cbfb3c)||check(0x194ee0d9,0x1ab6cd27))
        g_172e520[0x2828]=0;
}

// @func 0x00007af0
I32 sub_0007af0(char* dst,const char* fmt,...)
{
    va_list ap;
    va_start(ap,fmt);
    int rc=vsnprintf(dst,64,fmt,ap);
    va_end(ap);
    return rc;
}

#include "unk/facts.h"
#include "unk/camera.h"
#include "unk/ndlib-fx.h"
struct Unk_PotentialTargets { void sub_06e1110(); };
extern Unk_PotentialTargets* g_161f5c0;
extern Unk_JobHandle *g_15560e0,*g_15560e8;
extern U8 g_172ad80[],g_1556125;
extern float g_1556128;
extern void *g_1524870;
extern Unk_RainMgr rain1 __asm__("g_1a94480");
struct Unk_RippleMgr;
extern Unk_RippleMgr ripple1 __asm__("g_1a93220");
void sub_0c11ac0(Unk_RippleMgr*);
void sub_0c122a0(Unk_RippleMgr*);
void sub_0c122b0(Unk_RippleMgr*);
void sub_09b44f0(Unk_NdFrameState*);
void sub_005e600();
void sub_0065b20();
void sub_06c8b70();
void sub_0aa4830();
I32 sub_03b2bc0();
struct Unk_15198f8;
extern Unk_15198f8 g_15198f8;
void sub_00727a0(Unk_15198f8*);
struct Unk_GameHud;
void sub_0a72700(Unk_EventQueue*);
void sub_0a78470(Unk_ProcessMgr*,U32);
void sub_0a79cd0(Unk_ProcessMgr*);
void sub_0a78450(Unk_ProcessMgr*);
void sub_0a78750(Unk_ProcessMgr*);
void sub_00c9f50(Unk_NpcManager*);
struct Unk_DebrisWind { void sub_02bbf60(); };
extern U8 g_158b530[];
extern Unk_GameHud hud1 __asm__("g_15ff120");
void sub_0612990(Unk_GameHud*,float);
struct Unk_OffscreenIndicator { void PostProcessUpdate(); };
extern Unk_OffscreenIndicator g_1600280;
struct Unk_LightFuncMgr;

void sub_0a61fc0(Unk_LightFuncMgr*);
struct Unk_LutTableMgr;
extern Unk_LutTableMgr* g_1961b70;
void sub_0b212d0(Unk_LutTableMgr*);
struct Unk_ProbeHistory;
extern U8 g_1608c60[];
void GatherBulletProbe(Unk_ProbeHistory*);
void sub_0777150(Unk_SsManager*);
void sub_074b1a0(Unk_CameraManager*);
void sub_074b750(Unk_CameraManager*);
void sub_074b300(Unk_CameraManager*);
void sub_09ffe30(void*,U32);
void sub_0a00660(void*,U32,bool);
void sub_0a01dc0(void*,U32,bool);
void PreUpdateCameraAnimation(Character*);
void sub_068cfb0();
void sub_0718da0(Unk_1622210*);
void sub_06520b0();
void sub_0a7d510();


// @func 0x00007480
Unk_FactSetResult sub_0007480(FactDictionary* dict,const FactEntry* value)
{
    I32 pos=dict->LowerBound(value->m_key);
    FactEntry* where=dict->m_entries+pos;
    if (U64(pos)<dict->m_count&&where->m_key==value->m_key) {
        where->m_value=value->m_value;
        return {where,true};
    }
    if (dict->m_count>=dict->m_capacity) {
        RECON_ASSERTF(false,"kEnableCapacityAsserts == 0","../../shared/src\\corelib/containers/map-array.h",
                      "Set",249,"exceeded MapArray capacity of %u",dict->m_capacity);
        return {dict->m_entries+dict->m_count,false};
    }
    for (I32 i=I32(dict->m_count);i>pos;--i) dict->m_entries[i]=dict->m_entries[i-1];
    *where=*value;
    ++dict->m_count;
    return {where,true};
}

// @func 0x00002600
static void PreProcessUpdate(uint64_t)
{
    sub_09b44f0((Unk_NdFrameState*)g_1524a70.field_18);
    if (auto* facts=GetDictionary(g_1643645,0x27e5a0d9)) {
        Unk_BoxedValue v={};
        v.m_type=1;
        v.m_value=g_15dee08[0x32];
        FactEntry copy(0x7cbc142f,v);
        sub_0007480(facts,&copy);
    }
    if (g_1556125) {
        ((Unk_NdHud*)&hud1)->sub_0af4740(0x400000);
        sub_0612990(&hud1,g_1556128);
    }
    g_waterMgr.sub_0c18da0();
    rain1.sub_0c13e10();
    sub_0c122b0(&ripple1);
    sub_00727a0(&g_15198f8);
    sub_005e600();
    call<void>(g_1524870,8);
    if (g_15dee08[0x32]) sub_03b2bc0();
    sub_0a72700(&g_176fe00);
    sub_074b1a0(sub_0748060(0));
    sub_074b1a0(sub_0748060(1));
    g_15e1f70[0].sub_04b8ca0();
    if (GetPlayer(0)) g_15e1f70[0].sub_04b4470();
    I32 priority=4;
    if (!g_1520720->vtbl->slot_38(g_1520720)&&sub_0a582a0(&g_1754d68))
        priority=g_saveMgr.sub_0809f70()?4:0;
    sub_0a4c3b0(&g_1525260,priority);
    sub_0065b20();
    sub_06c8b70();
    sub_0777150(&g_1642b90);
    g_waterMgr.sub_0c18cf0();
    rain1.sub_0c13db0();
    sub_0c122a0(&ripple1);
    sub_0a61fc0((Unk_LightFuncMgr*)g_1757da0);
    sub_0b212d0(g_1961b70);
    g_17a8d00.sub_0ac1360();
    sub_0aa4830();
    GatherBulletProbe((Unk_ProbeHistory*)g_1608c60);
    GatherBulletProbe((Unk_ProbeHistory*)(g_1608c60+0x2a10));
    g_1600280.PostProcessUpdate();
    ((Unk_NdFrameState*)g_1524a70.field_18)->sub_09b4670();
    g_16e1f40.sub_0948640();
}

// @func 0x00005490
static void PreRenderFxWork(uint64_t)
{
    sub_0a34ac0(g_172e520,g_1520720->vtbl->slot_38(g_1520720));
    sub_0c11ac0(&ripple1);
    rain1.sub_0c14440();
    call<void>(g_173f590,0x18);
}

// @func 0x00005a30
static void PhysicsUpdate(uint64_t)
{
    ((Unk_DebrisWind*)g_158b530)->sub_02bbf60();
    HavokStep();
    sub_068d460();
}

static void launch1(void (*fn)(uint64_t),Unk_JobHandle** job,U64 flags=0)
{
    Unk_JobDesc desc={};
    desc.field_00=fn;
    desc.field_38=flags;
    sub_0c6ad30(&desc,1,job,"",0,"",3,63);
}

// @func 0x000075e0
void sub_00075e0(U32 bucket,bool join)
{
    sub_09ffe30(g_172ad80,bucket);
    sub_0a78470(&g_1769bb0,bucket);
    if (bucket==4) {
        for (I32 i=0;i<2;++i)
            if (auto* p=GetPlayer(i)) PreUpdateCameraAnimation(p);
    }
    sub_0a79cd0(&g_1769bb0);
    bool paused=field<float>(g_1524a70.field_18,0x60)==0;
    if (join) {
        sub_0c6b090(g_15560e0,0,0);
        sub_07c9fd0((Unk_CharacterManager*)g_1645d10);
    }
    if (g_1524d10[0xe4]) sub_0a00660(g_172ad80,bucket,paused);
    else sub_0a01dc0(g_172ad80,bucket,paused);
    g_17a8d00.sub_0ac1570(bucket);
    g_17a8d00.sub_0ac1f10(bucket);
    if (bucket==4) {
        for (I32 i=0;i<2;++i) {
            auto* camera=sub_0748060(i);
            sub_074b750(camera);
            if (paused||!GetPlayer(i)) sub_074b300(camera);
        }
        sub_068cfb0();
    } else if (bucket==6) sub_0718da0(&g_1622210);
    else if (bucket==7) launch1(NpcManagerPostProcessUpdate,&g_15560e8,16);
    sub_0a72700(&g_176fe00);
}

// @func 0x000028f0
static void UpdateProcesses(uint64_t)
{
    auto check=[](){
        RECON_ASSERT(g_161f5c0,"s_pAiPotentialTargets","../../shared/src\\ailib/util/potential-targets.h","Get",23);
        g_161f5c0->sub_06e1110();
    };
    sub_0a78450(&g_1769bb0);
    for (U32 i=0;i<4;i++) sub_00075e0(i,false);
    launch1(CharacterSetupLegIk,&g_15560e0);
    check();
    sub_00075e0(4,true);
    sub_00c9f50(sub_00d5900());
    check();
    sub_00075e0(5,false);
    sub_0a78750(&g_1769bb0);
    sub_00075e0(6,false);
    sub_00075e0(7,false);
    if (field<U8>(&g_1769bb0,2)) sub_0a7d510();
    sub_06520b0();
}

void sub_0acf4f0();
static NdGameObject* object1(void* ref)
{
    auto& h=field<Unk_ProcessHandle>(ref,0xa0);
    return (NdGameObject*)sub_07dc010((const Process*)Unk_ProcessFromHandleNoMark(h.m_pRec,h.m_id));
}

// @func 0x00007a40
static void sub_0007a40(Unk_AnimData* ref,void* context)
{
    auto* p=object1(ref);
    if (p&&sub_07e0050(p)) {
        // Original also supplies the draw control and *context + 0x230.
        // TU 1266 reduces the hook to a bare return.
        (void)context;
        sub_0acf4f0();
    }
}

// @func 0x00007b90
static void sub_0007b90(Unk_AnimData* ref,void*)
{
    if (auto* p=object1(ref))
        if (auto* dc=(IDrawControl*)sub_07e0050(p)) Relink(dc);
}

extern U32 g_1555f08,g_1555f0c;
extern U8 g_1556130[],g_15562e0[];
extern Unk_JobNameRecord g_1555f18[19];
void PostProcessUpdate(uint64_t);
static void PostRenderCameraFinalized(uint64_t);
static void GameFramePreRenderUpdate(uint64_t);
static void GameFramePostRenderUpdate(uint64_t);

// @func 0x00007c40
void sub_0007c40()
{
    g_1555f08=g_1555f0c=g_1555f10=0;
    for (int i=0;i<3;i++) field<U32>(g_1556130,4*i)=0;
    field<void*>(g_1556130,16)=g_1556130+28;
    field<U32>(g_1556130,24)=100;
    __sync_lock_test_and_set((U64*)g_15562e0,0);
    field<U64>(g_15562e0,16)=0;
    Unk_JobNameRecord* record=g_1555f18;
    sub_0002570(record++,"NpcPostRenderUpdate",NpcPostRenderUpdate);
    sub_0002570(record++,"NpcPostRenderUpdateAfterHavokStep",NpcPostRenderUpdateAfterHavokStep);
    sub_0002570(record++,"PreProcessUpdate",PreProcessUpdate);
    sub_0002570(record++,"NpcManagerPostProcessUpdate",NpcManagerPostProcessUpdate);
    sub_0002570(record++,"CharacterSetupLegIk",CharacterSetupLegIk);
    sub_0002570(record++,"UpdateProcesses",UpdateProcesses);
    sub_0002570(record++,"PostProcessUpdate",PostProcessUpdate);
    sub_0002570(record++,"PostRenderCameraFinalized",PostRenderCameraFinalized);
    sub_0002570(record++,"UpdateRagdollsJob",UpdateRagdollsJob);
    sub_0002570(record++,"PreRenderFxWork",PreRenderFxWork);
    sub_0002570(record++,"SimpleNpcManagerPreRenderUpdateJob",SimpleNpcManagerPreRenderUpdateJob);
    sub_0002570(record++,"GameFramePreRenderUpdate",GameFramePreRenderUpdate);
    sub_0002570(record++,"PhysicsUpdate",PhysicsUpdate);
    sub_0002570(record++,"PlayerProbesJob",PlayerProbesJob);
    sub_0002570(record++,"FrameEndMiscJob",FrameEndMiscJob);
    sub_0002570(record++,"LevelMgrPreUpdateJob",LevelMgrPreUpdateJob);
    sub_0002570(record++,"GameFramePostRenderUpdate",GameFramePostRenderUpdate);
    sub_0002570(record++,"GameLoopUpdate",GameLoopUpdate);
    sub_0002570(record++,"FrameSpawnerJob",FrameSpawnerJob);
}

#include "unk/render.h"
struct Unk_SelectGeoState;
extern Unk_SelectGeoState g_181a480;
extern U8 g_16477d0[];
extern float g_15560f8;
void sub_0ae43b0(Unk_SelectGeoState*);
void sub_084af20(I32,float);
void sub_001faf0();
void sub_0849c30(Unk_14e4460*);
void sub_04fa0a0();
void sub_0777170();
void sub_0775cb0(Unk_SsManager*);
void sub_0a34e90(U8*);
void sub_006ec50();
void sub_076a560();
void sub_00da790();
void sub_0aec220(Unk_SurferProbe*);
void sub_0051a40();
void sub_09c40a0();
void sub_09d4120();
void sub_00839d0();
void UpdatePadLightBar();


// @func 0x000037e0
void PostRenderCameraFinalized(uint64_t)
{
    if (g_181a770[0x698]) {
        void* view=sub_0aa82a0(0);
        Unk_AnimSlotMask mask;
        for (int i=0;i<64;i++)
            mask.m_words[i]=~field<U64>(g_172ad80,i*8)&field<U64>(g_172ad80,0x200+i*8)&
                            ~field<U64>(g_172ad80,0x800+i*8);
        sub_09ffcc0((Unk_AnimMgr*)g_172ad80,&mask,sub_0007a40,&view);
    }
    sub_0a625e0((Unk_LightFuncMgr*)g_1757da0);
    sub_001faf0();
    if (!field<U8>(g_156a488,0x34c5)) {
        sub_084af20(0,g_15560f8);
        sub_084af20(1,g_15560f8);
    }
    UpdatePadLightBar();
    sub_0849c30((Unk_14e4460*)g_1520728);
    sub_04fa0a0();
    ((SaveManager*)g_16477d0)->Update();
    sub_0777170();
    sub_0775cb0(&g_1642b90);
    sub_0a34e90(g_172e520);
    g_16e1f40.sub_0948290();
    sub_006ec50();
    sub_076a560();
    sub_00da790();
    sub_0aec220(&g_181af80);
    sub_0ae43b0(&g_181a480);
    if (field<float>(g_1524a70.field_18,0x60)!=0) sub_0051a40();
    sub_09c40a0();
    g_1721c50.sub_09d49f0();
    if (g_1524d10[0xe2]) sub_09d4120();
    sub_00839d0();
}

#include "unk/loading-screen-state.h"
#include "unk/ndlib-gui.h"
#include "unk/gamelib-player.h"
extern U8 g_1519a60[],g_1647390,g_1647391,g_15207a0[],g_15ffd10[],g_158d680[];
extern Unk_181dc20 g_181dc20;
void sub_04b1c40();
void sub_04b1c50();
void sub_04b1c60();
void sub_08421f0(struct Unk_NdMessageManager*,void*);
void sub_0671e20(const U8*);
void sub_0313330(void*,Unk_WindowContext*,void*);
void sub_0bac140(Unk_WindowContext*);
I32 sub_03b3730(Unk_WindowContext*);
void sub_0baeca0(const Unk_HudTextParams*,const char*);

static void hudBoundary1()
{
    auto& q=g_181db90;
    auto* node=(Unk_HudDrawItem*)q.m_arena.Allocate(0x18,16);
    RECON_ASSERTF(node,"itemPlace",".\\ndlib/render/gui/hud-draw-queue.h","PushItem",204,
                  "HudDrawQueue is out of space");
    node->m_type=0x3045;
    node->m_prev=q.m_list.m_prev;
    node->m_next=node->m_prev->m_next;
    node->m_next->m_prev=node;
    node->m_prev->m_next=node;
}


// @func 0x00003d00
void sub_0003d00()
{
    Unk_WindowContext win(0,nullptr),second(0,nullptr),overlay(1,nullptr);
    if (auto* p=GetPlayer(0)) {
        if (g_1647390||g_1647391) field<Unk_NdPlayerCollision>(p,0x1e30).sub_07fdda0();
        if (g_15207a0[0x3c]) sub_04b1c40();
        if (g_15207a0[0x3d]) sub_04b1c50();
        if (g_15207a0[0x3e]) sub_04b1c60();
    }
    sub_0abdcb0((Unk_RenderTargetMgr*)g_17a1290,win.m_08,1,true);
    sub_0b30060(win.m_08,0,0,float(field<U32>(&g_179f820,8)),float(field<U32>(&g_179f820,12)),0,1);
    U64 scope;
    sub_0af1270(&scope);
    sub_08421f0((Unk_NdMessageManager*)g_15ffd10,nullptr);
    sub_0af1280(&scope);
    sub_0671e20((const U8*)g_1524a70.field_00);
    ((Unk_LoadingScreen*)g_1519a60)->sub_0074730();
    void* arg=field<void*>(&g_177f750,0x20);
    sub_0af1270(&scope);
    sub_0313330(g_158d680,nullptr,arg);
    sub_0af1280(&scope);
    sub_0bac140(&win);
    sub_0af1270(&scope);
    sub_03b3730(nullptr);
    hudBoundary1();
    sub_0af1280(&scope);
    sub_0af1270(&scope);
    sub_0af1e90(&g_181dc20,sub_0baeca0);
    hudBoundary1();
    sub_0af1280(&scope);
}

#include <string.h>
void sub_0b5ccf0(U8*);
extern U8 g_1a53a60[],g_179ca70[];
extern struct Unk_DecalEmitterList g_1694c60;
void sub_08c12d0(Unk_DecalEmitterList*);
bool sub_0be1350(int);
void sub_08ccf40(struct Unk_ParticleMgr*,I32,U8*,bool);
void sub_08cd0c0(Unk_ParticleMgr*);
void sub_0672860(struct Unk_ProbeHistory*);
void sub_093a880();
void sub_0610670(Unk_GameHud*,void*,void*,I32);
void sub_0aa56e0(void*);
void sub_071a090(Unk_1622210*);
void sub_0004070();
void sub_031c000(void*,void*);
void sub_0b22340(Unk_LutTableMgr*);
U8* sub_0aae490();
void sub_0aae4a0(U8*,const void*);

// @func 0x000054f0
void GameFramePreRenderUpdate(uint64_t)
{
    bool skip=g_1520720->vtbl->slot_38(g_1520720);
    sub_0b5ccf0(g_1a53a60);
    sub_08c12d0(&g_1694c60);
    g_16970f0[0xf1d]=g_15dee08[0x32]?(field<I32>(g_15d5d40,0x57a8)!=3||!GetPlayer(0)):sub_0be1350(0);
    bool flag=!field<U32>(g_181a770,0x348)&&!g_1520720->vtbl->slot_38(g_1520720)&&
        (g_181a770[0x6df]|g_1519a60[0x20]);
    Unk_AllocContext ctx={0x31};
    auto** views=(void**)sub_0c811e0(16,&ctx);
    views[0]=sub_0c81190(0x1110,&ctx);
    views[1]=sub_0c81190(0x290,&ctx);
    memcpy(views[0],g_1a85e50,0x1110);
    memcpy(views[1],sub_0aa82a0(0),0x290);
    sub_08ccf40((Unk_ParticleMgr*)g_16970f0,1,(U8*)views,flag);
    Unk_JobHandle *npc=nullptr,*fx=nullptr,*rag=nullptr;
    launch1(SimpleNpcManagerPreRenderUpdateJob,&npc);
    for (U32 i=0;i<field<U32>(&g_177f750,0x88);++i) g_17a8d00.sub_0ac3710(i);
    if (field<float>(g_1524a70.field_18,0x60)!=0)
        for (int i=0;i<2;i++) if (GetPlayer(i)) g_15e1f70[i].sub_04b58f0();
    sub_0672860((Unk_ProbeHistory*)g_1608c60);
    sub_0672860((Unk_ProbeHistory*)(g_1608c60+0x2a10));
    sub_093a880();
    call<void>(g_1520720,0x28);
    launch1(PreRenderFxWork,&fx);
    launch1(UpdateRagdollsJob,&rag,16);
    // Only this call depends on `skip` (test r14b; jne 0x58be skips just the call at 0x58bb); the
    // HUD buffer set-up and draw below run every frame.
    if (!skip)
        call<void>(&hud1,32);
    g_181db90.Init(sub_0c811e0(0x30000,&ctx),0x30000);
    alignas(64) U8 state[0x78];
    sub_0af1270(state);
    auto* v=(Unk_RenderViewCtx*)((U8*)&g_177f750+24);
    sub_0610670(&hud1,nullptr,(void*)sub_0abb180(v),0);
    ((void(*)(void*,void*,const Unk_RenderCamera*))(*(void***)&hud1)[5])(&hud1,nullptr,sub_0abb180(v));
    g_181db90.sub_0af0e90();
    ((Unk_NdHud*)&hud1)->sub_0af4060(nullptr,0,0);
    g_181db90.sub_0af0db0();
    ((Unk_NdHud*)&hud1)->sub_0af41e0(nullptr,0,0);
    sub_0af1280(state);
    sub_0aa56e0(g_179ca70);
    sub_0003d00();
    sub_0c6b090(npc,0,0);
    sub_0c6b090(fx,0,0);
    sub_071a090(&g_1622210);
    sub_0004070();
    sub_031c000(g_158d680+16,nullptr);
    sub_0c6b090(rag,0,0);
    sub_08cd0c0((Unk_ParticleMgr*)g_16970f0);
    sub_0c6b090(g_15560e8,0,0);
    g_15560e8=nullptr;
    sub_0b22340(g_1961b70);
    sub_0aae4a0(sub_0aae490(),g_1a85e50);
}

extern U8 g_17aaa21,g_1556124,g_1773ad0[],g_179f5d0[],g_15eed2c[],g_180cbc0[],g_1820740[];
extern U32 g_15560fc;
extern float g_1556100,g_1556300,g_1556310;
extern U64 g_1556108;
void* sub_09b1e60(int64_t);
void sub_09b1f40(void*);
bool sub_0a31590(Unk_1568970*);
bool sub_074a4e0(Unk_CameraManager*);
void sub_02b88a0();
U32 sub_03ee6b0(void*);
void sub_0a78440(Unk_ProcessMgr*);
void sub_09ff8a0(void*);
struct Unk_AmbientShadows;
void sub_0b27240(Unk_AmbientShadows*);
void sub_09341c0();
void sub_008aaa0();
void sub_0a348e0(U8*);
void sub_046c240();
void KickJob();
void WaitForJob();
void sub_077bff0(FactManager*);
void sub_0934aa0();
void sub_0ae0970(U8*);
void* sub_05b1b60(Process*);
void sub_05b0290(struct Unk_05afd30*);
void WaitUpdate(void*);
void sub_0009550();
void sub_0c7d0e0(const Unk_AllocContext*,bool);
U32 sub_0c6f800();
float sub_0c6f700();
#include <math.h>
static float seconds1(U64 ticks) {
    return float(ticks/g_153d958)+float(ticks%g_153d958)/float(g_153d958);
}

// @func 0x000067c0
void GameLoopUpdate(uint64_t)
{
    float start=seconds1(__rdtsc()-g_1b76778);
    auto* frame=sub_09b1e60(field<I64>(g_156a480,0x28));
    sub_09b1f40(frame);
    g_17aaa21=1;
    field<U64>(frame,0xc0)=__rdtsc();
    field<void*>(frame,0xa10)=g_1556130;
    field<void*>(frame,0xa18)=g_15562e0;
    bool menu=sub_0a31590(&g_1568970);
    sub_074a4e0(sub_0748060(0));
    auto* opts=(Unk_RenderOptions*)g_181a770;
    if (sub_0aebbf0(opts)&&!sub_0ab0670(&g_179f820)) sub_0aebea0(opts,1);
    if (menu&&g_15dee08[0x32]&&g_1556124) g_1556124=0;
    g_181db90.sub_0af1240();
    sub_0aebeb0(opts);
    sub_02b88a0();
    U32 mode=sub_03ee6b0(g_15d5d40);
    if (mode!=2&&(sub_0aebb90(opts)||sub_0aebcc0(opts)==1)) {
        if (mode==1) {
            if (!sub_0aebb60(opts)) {
                field<I32>(g_15d5d40,12)=3;
                sub_0aebea0(opts,2);
            }
        } else {
            if (sub_0aebcc0(opts)!=1) field<I32>(g_15d5d40,12)=3;
            sub_0aebea0(opts,1);
        }
    }
    ++field<U32>(g_156a480,0x30);
    if (field<float>(g_1524a70.field_18,0x60)!=0) ++field<U32>(g_156a480,0x38);
    sub_0a78440(&g_1769bb0);
    if (!field<U32>(g_1773ad0,0x100)) {
        for (U32 n=sub_0c6f800()&15;n;n--) {sub_0c6f800();sub_0c6f700();}
    }
    sub_09ff8a0(g_172ad80);
    g_17a8d00.FrameBegin();
    sub_0b27240((Unk_AmbientShadows*)g_1961cd8);
    call<void>(g_173f590,16);
    ((void(*)(void*,float))(*(void***)g_156a480)[3])(g_156a480,g_15560f8);
    call<void>(g_156a480,32);
    sub_09341c0();
    sub_008aaa0();
    if (sub_0a44910((Unk_Joypad*)((U8*)g_156a480+0x830))||
        (g_1520720->vtbl->slot_38(g_1520720)&&!field<U32>(g_158d680,8))||
        !field<U8>(g_156a488,0x2e3d)||
        !(field<float>(g_1a85e50,0xc50)||field<float>(g_1a85e50,0xc58)||field<float>(g_1a85e50,0xc54)))
        g_1555f10=g_156a480->field_130;
    sub_0a348e0(g_172e520);
    sub_046c240();
    sub_0c6af50(PreProcessUpdate,nullptr,1,"",0,"");
    sub_0c6af50(UpdateProcesses,nullptr,1,"",0,"");
    sub_0c6af50(PostProcessUpdate,nullptr,1,"",0,"");
    sub_0c6af50(PostRenderCameraFinalized,nullptr,0,"",0,"");
    sub_0c6af50(GameFramePreRenderUpdate,nullptr,1,"",0,"");
    KickJob();
    sub_0c6af50(GameFramePostRenderUpdate,nullptr,1,"",0,"");
    float first=seconds1(__rdtsc()-g_1b76778)-start;
    g_1556100+=first;
    WaitForJob();
    float resume=seconds1(__rdtsc()-g_1b76778);
    sub_077bff0((FactManager*)g_1643645);
    sub_0934aa0();
    sub_0ae0970(g_180cbc0);
    auto* characters=(Unk_CharacterManager*)g_1645d10;
    U32 count=field<U32>(characters,12);
    for (U32 i=0;i<count;i++) {
        if (auto* p=characters->GetCharacter(i))
            if (auto* entry=sub_05b1b60(p)) sub_05b0290((Unk_05afd30*)entry);
    }
    field<I64>(g_179f5d0,0x30)=field<I64>(g_179f5d0,0x28)=-1;
    WaitUpdate(g_1820740);
    U64 prior=g_1556108=g_1556118;
    g_1556118=__rdtsc();
    if (field<U8>(g_156a480,0x40)) {
        double interval=double(g_153d958)/field<float>(&g_179f820,0x54);
        g_1556118-=U64(__builtin_fmod(double(g_1556118),interval));
    }
    g_15560f8=seconds1(g_1556118-prior);
    void* settings=field<void*>(&g_1524a70,0);
    if (field<U8>(settings,0x2edc)) {
        float step=1.f/field<float>(settings,0x2ee0);
        while (g_15560f8<step) {
            g_1556118=__rdtsc();
            g_15560f8=seconds1(g_1556118-prior);
        }
        g_15560f8=step;
    }
    I32 ms=I32(double(g_15560f8)*1000);
    field<I32>(g_15eed2c,16)+=ms;
    if (!field<float>(g_156a480,0x60)) field<I32>(g_15eed2c,20)+=ms;
    frame=sub_09b1e60(field<I64>(g_156a480,0x28));
    field<U64>(frame,0xc8)=__rdtsc();
    sub_09b1f40(nullptr);
    g_17aaa21=g_181a770[0x3b6]=0;
    sub_0009550();
    bool paused=g_1524a70.field_18&&!field<float>(g_1524a70.field_18,0x60);
    const Unk_AllocContext contexts[]={{11},{12},{23},{32},{33}};
    for (auto& ctx:contexts) sub_0c7d0e0(&ctx,paused);
    float second=seconds1(__rdtsc()-g_1b76778)-resume;
    g_1556310=first+second;
    g_1556100+=second;
    ++g_15560fc;
    if (g_1556100>.5f) {
        g_1556300=g_1556100/g_15560fc;
        g_1556100=0;
        g_15560fc=0;
    }
}

#include "unk/game-vehicle.h"
extern class Unk_NetHelper_14b2980 g_1520050;
bool sub_0411e40(Unk_NetHelper_14b2980*) asm("_ZN21Unk_NetHelper_14b29808IsActiveEv");
void sub_07a27d0(Unk_LevelMgr*,float,bool);
const WantLoadInfo* sub_0794840(const Unk_LoadRegistry*,U32);
U32 sub_0791730();
void sub_0795260(Unk_LoadRegistry*);
void sub_0a7a230(Unk_ProcessMgr*);
void sub_0a79ab0(Unk_ProcessMgr*);
Unk_TaskNode* sub_0834370(void*);
Unk_TaskNode* sub_0834f80(void*,U32,U32,U32);
void sub_0836c10(Unk_TaskNode*);
extern U8 g_16f7c68[],g_1693b80[],g_16fa920[],g_15c3398[],g_156aed8[],g_1566e08[],g_15eed78[];
void sub_07113a0(Unk_1622210*);
void sub_0711220(Unk_1622210*);
void sub_0aa56b0(void*);
void sub_08a8ea0(void*);
U32 sub_0020280();
void sub_09adb60(void*);
using List54=Unk_1569520;

void sub_004a440(List54*);
void sub_04e8b30(I32);

void sub_074d9b0(Unk_CameraManager*);
I32 sub_03b2ea0();
void sub_03bbcc0(void*,int);
void sub_006ee60(void*,I32);
void ProcessAllRequests(void*);
void sub_0841d70(struct Unk_NdMessageManager*,U32);
void KickUpdate(void*,const Unk_StreamingState*);
void sub_07771e0(Unk_SsManager*);
void sub_00fe060(void*);
float sub_08e41b0();
void sub_0903b80();
void HavokSyncAllRigidBodies();
void sub_0a726c0();
void sub_0bc1710();
void sub_0bc2260(Unk_JobHandle**,struct Unk_ScriptLoadBatch*,bool);
void UpdateLutTextureHashTable(Unk_LutTableMgr*);
void sub_0648850();
void sub_08e3210();
void sub_04f8dc0(void*);
void sub_0ba0f10();
void sub_0bc2310();
void sub_0bedbf0(U32);
void sub_0a31570(Unk_1568970*,bool);

// @func 0x00005b50
void GameFramePostRenderUpdate(uint64_t)
{
    bool skip=g_1520720->vtbl->slot_38(g_1520720);
    sub_07113a0(&g_1622210);
    Unk_JobHandle* level=nullptr;
    launch1(LevelMgrPreUpdateJob,&level,16);
    sub_0aa56b0(g_179ca70);
    g_1601020.sub_065e9c0();
    sub_08a8ea0(g_1693b80);
    sub_0020280();
    sub_09adb60(g_16fa920);
    sub_004a440(sub_004abc0());
    if (!skip) {
        sub_04e8b30(0);
        if (g_15dee08[0x32]&&sub_0411e40(&g_1520050)) sub_04e8b30(1);
    }
    g_1769bb0.ExecuteProcessScriptUpdate();
    sub_0a72700(&g_176fe00);
    sub_0bccc20(0);
    for (int i=0;i<2;++i) sub_074d9b0(sub_0748060(i));
    if (g_15dee08[0x32]) sub_03b2ea0();
    if (g_16f7c68[0x2c88]) {
        if (g_15dee08[0x32]) sub_03bbcc0(g_15c3398,0);
        sub_006ee60(g_156aed8,0);
    }
    sub_0c6b090(level,0,0);
    sub_0a58770();
    sub_07a27d0(g_1524a70.field_48,g_181a770[0x6df]?20.f:.01f,true);
    sub_0a58770();
    Unk_AnimSlotMask mask;
    for (int i=0;i<64;i++)
        mask.m_words[i]=~field<U64>(g_172ad80,i*8)&field<U64>(g_172ad80,0x200+i*8)&
                        ~field<U64>(g_172ad80,0x800+i*8);
    sub_09ffcc0((Unk_AnimMgr*)g_172ad80,&mask,sub_0007b90,nullptr);
    ProcessAllRequests(g_1566e08);
    Unk_JobHandle *npc=nullptr,*misc=nullptr,*player=nullptr,*physics=nullptr,*after=nullptr;
    launch1(NpcPostRenderUpdate,&npc,16);
    sub_0711220(&g_1622210);
    auto* mgr=g_1524a70.field_48;
    U32 id=field<U32>(mgr,0x104);
    auto notify=[](){
        field<U32>(g_1524a70.field_48,0x104)=0;
        sub_0841d70(field<Unk_NdMessageManager*>(&g_1524a70,0x78),0xbaa90914);
    };
    if (id) {
        if (sub_07a0370(mgr,id)) notify();
        if (!sub_0794840(g_1524a70.field_40,id)) {
            sub_0c84610(6);
            sub_0c84a70("Was stalling for level '%s' that's no longer in the want load list, aborting\n","");
            notify();
        }
    }
    Unk_StreamingState stream;
    stream.sub_0a5a6a0();
    sub_0a582f0(&g_1754d68,&stream);
    ((void(*)(void*,void*))(*(void***)g_1520720)[12])(g_1520720,&stream);
    ((SaveManager*)g_16477d0)->sub_0809f90(&stream);
    KickUpdate(g_1820740,&stream);
    sub_07771e0(&g_1642b90);
    sub_0791730();
    launch1(FrameEndMiscJob,&misc,16);
    if (field<float>(g_1524a70.field_18,0x60)!=0) {
        launch1(PlayerProbesJob,&player);
        sub_00fe060(g_1575e50);
    }
    if (sub_08e41b0()>0) sub_0903b80();
    HavokSyncAllRigidBodies();
    launch1(PhysicsUpdate,&physics,16);
    Unk_JobDesc desc={};
    desc.field_00=NpcPostRenderUpdateAfterHavokStep;
    desc.field_38=16;
    field<Unk_JobHandle*>(&desc,24)=physics;
    field<Unk_JobHandle*>(&desc,32)=npc;
    sub_0c6ad30(&desc,1,&after,"",0,"",3,63);
    if (player) sub_0c6b090(player,0,0);
    sub_0c6b090(misc,0,0);
    if (after) sub_0c6b090(after,0,0);
    if (physics) sub_0c6b090(physics,0,0);
    if (npc) sub_0c6b090(npc,0,0);
    ((Unk_AnimTexStreamer*)g_1959840)->sub_0b0e4b0();
    sub_0a726c0();
    sub_0bc1710();
    sub_07113a0(&g_1622210);
    Unk_JobHandle* scripts=nullptr;
    sub_0bc2260(&scripts,field<Unk_ScriptLoadBatch*>(g_15560f0,0),false);
    sub_0c6b090(scripts,0,0);
    UpdateLutTextureHashTable(g_1961b70);
    if (!field<U8>(field<void*>(&g_1524a70,16),0x32)||field<U32>(g_15d5d40,0x57a8)!=3)
        sub_0648850();
    sub_0a726c0();
    sub_0795260(g_1524a70.field_40);
    sub_0a79cd0(&g_1769bb0);
    sub_0a7a230(&g_1769bb0);
    sub_0a79ab0(&g_1769bb0);
    sub_08e3210();
    sub_04f8dc0(g_15eed78);
    sub_0ba0f10();
    sub_0bc2310();
    bool step=false;
    if (field<U8>(&g_1568970,0x17)&&!field<void*>(&g_1568970,32)) {
        U64 pressed=field<U64>(g_156a480,0x900);
        U64 held=field<U64>(g_156a480,0x910);
        if (field<U8>(g_156a488,0x2e83)) step=(pressed&8)!=0;
        else {
            U32 bit=field<U8>(g_156a488,0x2e84)?512:2048;
            auto& repeat=field<I32>(g_156a488,0x31cc);
            I32 now=g_156a480->field_130;
            if (pressed&bit) {repeat=now+300;step=true;}
            else if (!(held&bit)) repeat=0;
            else if (repeat&&now>=repeat) {
                repeat=now+I32((1.f/field<I32>(g_156a488,0x31c8))*300);
                step=true;
            }
            if ((held&0x4008)==0x4008) step=true;
        }
        if (held&1) sub_0bedbf0(~0u);
        if (field<U8>(g_156a480,0x910)&2) sub_0bedbf0(1);
    }
    sub_0a31570(&g_1568970,step);
    if (call<bool>(g_156a488,0x30)) {
        auto* task=sub_0834370(g_164a780);
        I32 threshold=task&&field<U32>(task,44)==0x96414b8e?4500:18000;
        if (I32(g_156a480->field_130-g_1555f10)>threshold) {
            g_1555f10=g_156a480->field_130;
            if (auto* next=sub_0834f80(g_164a780,0x6e51b48f,0xf26a97ed,0x9ba523bf))
                sub_0836c10(next);
        }
    }
}

extern U8 g_158bf10[];
extern float g_152606c;

extern Unk_OffscreenIndicator g_1600368;
void sub_02f0d80(void*);
void sub_02f3b70(void*);
void initScriptBatch1(Unk_ScriptLoadBatch*,const Unk_AllocContext&) asm("_ZN19Unk_ScriptLoadBatchC2ERK16Unk_AllocContext");
void sub_0bc16a0(Unk_ScriptLoadBatch*);
struct Unk_CaptureSavePng;
extern Unk_CaptureSavePng g_163ab88;
void sub_075c020(Unk_CaptureSavePng*);
struct Unk_CutsceneCapture;
extern Unk_CutsceneCapture g_163a6e0;
void sub_075b300(Unk_CutsceneCapture*);
void RunCameras(Unk_CameraManager*,void*);
void sub_0711000(Unk_1622210*);
void sub_0be05f0();
void sub_04e8a50(I32);
bool sub_0314600(const void*);
void sub_08045d0(void*,bool(*)(Unk_Region*),void*);
void sub_003fca0();
void sub_03efa90(void*);

// @func 0x00002ca0
void PostProcessUpdate(uint64_t)
{
    sub_0007830();
    sub_02f0d80(g_158bf10);
    Unk_AllocContext ctx={11};
    auto* batch=(Unk_ScriptLoadBatch*)sub_0c81270(0x28,&ctx,16);
    initScriptBatch1(batch,ctx);
    field<Unk_ScriptLoadBatch*>(g_15560f0,0)=batch;
    sub_0bc16a0(batch);
    sub_075c020(&g_163ab88);
    sub_075b300(&g_163a6e0);
    auto* opts=(Unk_RenderOptions*)g_181a770;
    auto& count=field<U32>(&g_177f750,0x88);
    for (U32 i=0;i<count;i++)
        if (!i||sub_0aebb90(opts))
            RunCameras(sub_0748060(i),(U8*)&g_177f750+0x18+0x38*i);
    sub_07113a0(&g_1622210);
    sub_0711000(&g_1622210);
    sub_0be05f0();
    if (!g_1520720->vtbl->slot_38(g_1520720)) {
        sub_04e8a50(0);
        if (g_15dee08[0x32]&&sub_0411e40(&g_1520050)) sub_04e8a50(1);
    }
    g_152606c=!sub_0314600(g_158d680)&&count>1?.75f:1;
    g_180cb90=!sub_0314600(g_158d680)&&count>1?g_1526064:0;
    sub_08045d0(g_1647396,sub_0002a80,nullptr);
    sub_003fca0();
    sub_02f3b70(g_158bf10);
    auto* left=(Unk_RenderCamera*)((U8*)&g_172db10[0]+0x40);
    auto* right=(Unk_RenderCamera*)((U8*)&g_172db10[1]+0x40);
    if (field<U32>(&g_17aa770,0)<=5) {
        sub_0aa8300(1,sub_0ac48f0(&g_17aa770,right));
        sub_0aa8300(0,sub_0ac48f0(&g_17aa770,left));
    } else if (sub_0aebbc0(opts)) {
        memcpy(&g_172db10[1],&g_172db10[0],0x34);
        memcpy(right,left,0x290);
        Unk_RenderCamera a=*left,b=*left;
        field<U8>(&a,0x271)=field<U8>(&a,0x272)=1;
        field<U8>(&b,0x271)=1;
        field<U8>(&b,0x272)=0;
        sub_0aa8850(&a);
        sub_0aa8850(&b);
        sub_0aa8300(0,&a);
        sub_0aa8300(1,&b);
    } else {
        sub_0aa8300(1,right);
        sub_0aa8300(0,left);
    }
    if (g_15dee08[0x32]) sub_03efa90(g_15d5d40);
    g_1600280.PostProcessUpdate();
    g_1600368.PostProcessUpdate();
}

#include "unk/msg.h"
extern void* g_1a7bc10[];
extern U8 g_17152a4,g_17152a5,g_17152a6;
void sub_0ba5500(void*);
I32 sub_0bacdb0(U32,const char*,float);
void sub_0badd90(Unk_WindowContext*,float,float,U32,const char*,...);
bool sub_0c648a0();
bool sub_0c648b0();
bool sub_0056a20(void*,U32);
bool sub_0791870();
bool sub_0791860();
bool sub_0b28670();
U8* sub_09b1f00();
void sub_0c823f0(U32);
void sub_080ad50(SaveManager*,Unk_WindowContext*);
void sub_0a30ce0(void*);
void sub_0bac140(Unk_WindowContext*);
void sub_0ac9380();
void sub_0ae4bd0(const Unk_SelectGeoState*,Unk_WindowContext*);
void sub_0befa90(void*,Unk_MsgOutput*,Unk_MsgOutput*,Unk_MsgOutput*);
void sub_0bedd20(U32);
static float lineHeight1()
{
    if (!g_1a7bc10[0]) {
        Unk_AllocContext ctx={19};
        PushAllocator(&ctx,"",0,"");
        void* p=operator new(48);
        sub_0ba5500(p);
        g_1a7bc10[0]=p;
        PopAllocator();
    }
    U32 metrics=field<U32>(g_1a7bc10[0],28);
    return float((metrics&65535)+(metrics>>16));
}

// @func 0x00004070 sym=_Z11sub_0004070v
void sub_0004070()
{
    Unk_WindowContext win(1,nullptr);
    auto edge=[](int off){return float(field<I32>(&g_179f820,off));};
    float right=edge(0x44),y=edge(0x40);
    float prefix=sub_0bacdb0(0,"T2PROTO ",1);
    float x=right-sub_0bacdb0(0,"%3.0f%%",1);
    auto settings=[](){return field<U8*>(&g_1524a70,0);};
    if (!settings()[0x2e87]&&settings()[0x2e81]) {
        if (g_178b800>0) {
            float seconds=1.f/g_178b800;
            U32 color=seconds-.00005f>.02f?0xff0000ff:seconds>1.f/58?0xff00ffff:0xff00ff00;
            sub_0badd90(&win,x,y,color,"%6.2f FPS",g_178b800);
            y+=lineHeight1();
            sub_0badd90(&win,x,y,color,"%6.2f ms",seconds*1000);
            y+=lineHeight1();
            bool hybrid=sub_0c648a0()&&sub_0c648b0();
            bool debug=!hybrid&&!sub_0c648b0();
            bool proto=sub_0056a20(g_156a488,0x8000);
            if (hybrid||debug||proto) {
                auto* label=hybrid?(proto?"   T2PROTO HYBRID":"   HYBRID"):
                    debug?(proto?"   T2PROTO DEBUG":"   DEBUG"):"   T2PROTO";
                sub_0badd90(&win,x-(proto&&(hybrid||debug)?prefix:0),y,0xff0000ff,label);
                y+=lineHeight1();
            }
            sub_0bacdb0(0,"%6.2f ms",1);
            lineHeight1();
        }
        if (sub_0791870()) sub_0bade40(&win,0xffff4c4c," Blu-ray Copying",x,y,.6f,.6f);
        else if (sub_0791860()) sub_0bade40(&win,0xff00ffff,"PlayGo Downloading",x,y,.6f,.6f);
        auto* cfg=(U8*)g_156a488;
        if (g_108e120>=0||cfg[0x2e3d]) {
            float left=edge(0x3c),base=edge(0x48)-lineHeight1();
            sub_0badd90(&win,left,base,0xc0e0e0e0,"Build: %d%s",g_108e120," FINAL");
            const char* mode=cfg[0x2e3d]?(cfg[0x2e3e]?"emuledisc":"disc"):"";
            sub_0badd90(&win,left,base,0xc0e0e0e0,"Build: %d%s %s %s",g_108e120," final",mode,cfg+0x2ef0);
            sub_0badd90(&win,left,base+lineHeight1(),0xc0e0e0e0,"Built: %s @ %s","Sep 30 2020","12:26:54");
        }
        auto bottom=[&](const char* text,U32 color,int line) {
            float margin=edge(0x44)-sub_0bacdb0(0,text,1)-10;
            sub_0badd90(&win,margin,edge(0x48)-lineHeight1()*line,color,text);
        };
        if (g_17152a6) bottom("Power Save Enabled",0xff0000ff,1);
        if (!g_17152a4||!g_17152a5) bottom("No Keyboard Focus",0xff00ff00,2);
        if (g_181a770[0xfb]) {
            static const char* labels[]={"Textures","Buffers","Rendertargets","Depth-stencil","GPU Total"};
            float left=edge(0x3c),base=edge(0x48),dy=lineHeight1(),total=0,peak=0;
            for (int j=0;j<5;j++) {
                float mb=j==4?total:float(g_1a391f0[j])/1024;
                float high=j==4?peak:float(g_1a391f0[j+4])/1024;
                total+=mb;
                peak+=high;
                sub_0badd90(&win,left,base-(7-j)*dy,j==4?0xc0e0e0e0:0x80e0e0e0,
                            "%-13s : %6.1f MB     Max : %6.1f MB",labels[j],mb,high);
            }
        }
        if (g_1520720->vtbl->slot_38(g_1520720)) {
            int display=call<int>(g_1520720,0x50);
            int diff=call<int>(g_1520720,0x48)-display;
            call<void>(g_1520720,0x58);
            char a[64],b[64],c[64];
            sub_0007af0(a,"dis:%d",display);
            sub_0007af0(b,"dec:%d",diff);
            y+=lineHeight1();
            sub_0007af0(c,"D : %d",diff);
            sub_0badd90(&win,x,y,0xffffffff,c);
        }
        if (sub_0b28670()) {
            static const char* names[]={"3840x2160","3680x2070","3520x1980","3360x1890","3200x1800",
                                       "2880x1620","2560x1440","2240x1260","1920x1080"};
            U32 i=field<U32>(g_181a770,0xf0);
            U32 flags=field<U32>(g_181a770,0x7d0);
            char text[64];
            y+=2*lineHeight1();
            sub_0007af0(text,"%s%s%s",i<9?names[i]:"",flags&255?" CB":"",flags&0xff0000?" HDR":"");
            sub_0bade40(&win,0xff00ffff,text,edge(0x44)-45,y,.5f,.5f);
        }
        if (!settings()[0x2e87]&&g_181a770[0xda]) {
            auto* frame=sub_09b1f00();
            if (field<void*>(frame,0xa10)) {
                auto* lock=field<I64*>(frame,0xa18);
                for (U64 spin=1;!__sync_bool_compare_and_swap(lock,0,-1);++spin) {
                    if (spin>10000) sub_0c823f0(1);
                    _mm_pause();
                }
                _mm_lfence();
                float shift=sub_0c648a0()&&sub_0c648b0()?20.f:0;
                alignas(16) U8 chart[0xa0]={},style[0x28]={};
                chart[1]=1;
                field<float>(chart,4)=-1;
                field<float>(chart,16)=field<float>(chart,20)=field<float>(chart,24)=1;
                sub_0c02f30((Unk_0c02ef0_Rect*)chart,"");
                sub_0c02ef0((Unk_0c02ef0_Rect*)chart,0,1120,shift+40,1210,shift+80);
                field<U32>(style,0)=1;
                field<U32>(style,12)=0x80c800ff;
                field<float>(style,28)=field<float>(style,32)=-1;
                sub_0c02f40((Unk_0c02ef0_Rect*)chart,&win,field<Unk_FloatRing*>(frame,0xa10),nullptr,(Unk_0c02f40_Style*)style);
                _mm_sfence();
                __sync_lock_release(lock);
            }
        }
    }
    sub_080ad50((SaveManager*)g_16477d0,&win);
    sub_0a30ce0(field<void*>(&g_1524a70,32));
    sub_0bac140(&win);
    sub_0ac9380();
    sub_0ae4bd0(&g_181a480,&win);
    if (!settings()[0x2e89]) {
        Unk_WindowContext overlay(0,nullptr);
        auto* persistent=sub_0c845c0(3);
        auto* pauseable=sub_0c845c0(4);
        sub_0befa90(&overlay,persistent,pauseable,sub_0c845c0(5));
        sub_0bedd20(4);
        sub_0bedd20(5);
    }
}
