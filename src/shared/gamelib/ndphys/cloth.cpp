// shared/src/gamelib/ndphys/cloth.cpp (TU 960, 0x939190..0x93b903, 24 functions).
// Reconstruction by o55-gphys-5.  Path from the assert file string.
//
// Cloth bookkeeping: the cloth owners (g_clothOwners, 64 process handles under a spin lock),
// the list of their composite-body parts, and the deferred release of cloth GPU buffers (up to
// kMaxClothReleaseInfos records of 0x220 bytes, released frames later by ClothReleaseBuffers).
// Declarations in unk/ndphys.h.
//
// Names with image evidence (assert function strings): AddClothOwner, ClothRelease;
// g_clothOwners, kMaxClothOwners, g_clothReleaseInfoCount, kMaxClothReleaseInfos, m_bufferCount and
// m_frameNumber from the assert text.
//
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/memory.h"          // Unk_SpinLockAcquire / Unk_SpinLockRelease
#include "unk/startup.h"         // Unk_AllocContext
#include "unk/corelib-memory.h"  // operator new[](size, context, align)
#include "unk/process.h"         // Process, Unk_ProcessFromHandle
#include "unk/ndlib-util.h"      // sub_09b1f00
#include "unk/game-object.h"     // NdGameObject (field_210)
#include "unk/ndphys.h"

#define CLOTH_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/ndphys/cloth.cpp"

enum { kMaxClothOwners = 64 };         // [N assert text] [V 0x939300]
enum { kMaxClothReleaseInfos = 64 };   // [N assert text] [V 0x93abb0]

static I32 g_16e18e8;   // g_clothReleaseInfoCount [N assert text]; accessed rip-relative [V 0x93aba7]

// The handle still names a live process (no access bookkeeping).
static inline bool HandleIsValid(const Unk_ProcessHandle& h)
{
    if (h.m_pRec == NULL || h.m_id == 0)
        return false;
    Process* p = h.m_pRec->m_pProcess;
    return p != NULL && p->field_8c == h.m_id;
}

static inline Process* HandleToProcess(const Unk_ProcessHandle& h)
{
    return Unk_ProcessFromHandle(h.m_pRec, h.m_id);
}

static inline Unk_CompositeBody* CompositeBodyOf(Process* p)
{
    return (Unk_CompositeBody*)((NdGameObject*)p)->field_210;
}

// @func 0x00939190
void AddClothOwner(Process* pOwner)
{
    Unk_SpinLockAcquire(&g_16e1e90);
    bool found = false;
    for (U64 ii = 0; ii < kMaxClothOwners; ii++) {
        RECON_ASSERT(HandleToProcess(g_16e1a90[ii]) != pOwner, "g_clothOwners[ii].ToProcess() != pOwner", CLOTH_FILE,
                     "AddClothOwner", 0x57);
        if (!HandleIsValid(g_16e1a90[ii])) {
            g_16e1a90[ii].m_pRec = pOwner ? pOwner->m_pHandle : NULL;
            g_16e1a90[ii].m_id = pOwner ? pOwner->field_8c : 0;
            found = true;
            break;
        }
    }
    RECON_ASSERTF(found, "found", CLOTH_FILE, "AddClothOwner", 0x61,
                  "Out of cloth owner slots, please increase kMaxClothOwners in cloth.cpp");
    Unk_SpinLockRelease(&g_16e1e90);
}

// @func 0x009393a0
// Every body of every cloth owner's composite body, in a new array (allocation context 0xb,
// alignment 4) terminated by NULL.  The caller does not free it in this TU.
void** sub_09393a0()
{
    U32 count = 0;
    for (U64 ii = 0; ii < kMaxClothOwners; ii++) {
        Process* pOwner = HandleToProcess(g_16e1a90[ii]);
        if (pOwner && CompositeBodyOf(pOwner))
            count += CompositeBodyOf(pOwner)->field_38;
    }
    Unk_AllocContext context;
    context.field_00 = 0xb;
    void** pList = new (&context, 4) void*[count + 1];
    memset(pList, 0, (count + 1) * sizeof(void*));
    void** pOut = pList;
    for (U64 ii = 0; ii < kMaxClothOwners; ii++) {
        Process* pOwner = HandleToProcess(g_16e1a90[ii]);
        if (pOwner && CompositeBodyOf(pOwner)) {
            for (U32 i = 0; i < CompositeBodyOf(pOwner)->field_38; i++)
                *pOut++ = sub_091a360(CompositeBodyOf(pOwner), i);
        }
    }
    return pList;
}

// @func 0x009395e0
// Empty; one caller (0xa8ecb0).  Parameters UNRESOLVED.
void sub_09395e0()
{
}

// Unreferenced functions returning 3 (no callers, no table slots); parameters UNRESOLVED.
// @func 0x0093a020
U32 sub_093a020()
{
    return 3;
}

// @func 0x0093a030
U32 sub_093a030()
{
    return 3;
}

// Unreferenced empty functions; parameters UNRESOLVED.
// @func 0x0093a2a0
void sub_093a2a0()
{
}

// @func 0x0093a2b0
void sub_093a2b0()
{
}

// @func 0x0093a840
// Sets byte +0x4f3 of every body of the cloth owners (the list is not freed here).
void sub_093a840()
{
    void** pList = sub_09393a0();
    for (void** p = pList; *p; p++)
        ((U8*)*p)[0x4f3] = 1;
}

// @func 0x0093ab90
// Unreferenced empty function; parameters UNRESOLVED.
void sub_093ab90()
{
}

// @func 0x0093aba0
// Queues the cloth's buffers for release: the frame number, field_528, field_540 and the 25
// buffers at +0x560, plus field_4b0 when field_1d8 is set.  Overflow asserts and still writes.
void ClothRelease(const Unk_ClothBody* pCloth)
{
    RECON_ASSERT(g_16e18e8 < kMaxClothReleaseInfos, "g_clothReleaseInfoCount < kMaxClothReleaseInfos", CLOTH_FILE,
                 "ClothRelease", 0x4f2);
    Unk_ClothReleaseInfo* pInfo = &g_16d9040[g_16e18e8++];
    pInfo->m_frameNumber = *(const U64*)sub_09b1f00();
    pInfo->field_200 = pCloth->field_528;
    pInfo->m_bufferCount = 1;
    pInfo->m_buffers[0] = pCloth->field_540;
    for (U32 i = 0; i < 25; i++)
        pInfo->m_buffers[pInfo->m_bufferCount++] = pCloth->field_560[i].field_00;
    pInfo->field_218 = NULL;
    if (pCloth->field_1d8)
        pInfo->field_218 = pCloth->field_4b0;
}


#include "unk/level.h"
#include "unk/render.h"

void* operator new(size_t size);
template<class T> static inline T& ClothAt(void* p,unsigned offset)
{
    return *(T*)((U8*)p+offset);
}

// @func 0x00939580
void sub_0939580(I32 frame)
{
    I32 count=sub_08eba80(frame);
    for (I32 i=0;i<count;++i) {
        void* context=sub_08eba90(frame,i);
        if (context) sub_0b2d1e0(&ClothAt<void*>(context,8),&ClothAt<void*>(context,24));
    }
    sub_08ebac0(frame);
}

// @func 0x009395f0
void sub_09395f0()
{
    for (void** p=sub_09393a0();*p;++p) {
        Process* owner=ClothAt<Process*>(*p,0x4e0);
        // Q14: capture the recipient and the 32-bit ID before writing the
        // four distinct argument slots.
        auto* receiver = owner ? owner->m_pHandle : nullptr;
        const U32 receiverId = owner ? owner->field_8c : 0;
        Unk_BoxedValue param0, param1, param2, param3, ret;
        const U32 objectId = ClothAt<U32>(ClothAt<void*>(*p, 0x150), 4);
        param0.m_type = 3;
        __builtin_memcpy(&param0.m_value, &objectId, sizeof(objectId));
        param1.m_type = 0;
        param1.m_value = 0;
        param2.m_type = 0;
        param2.m_value = 0;
        param3.m_type = 0;
        param3.m_value = 0;
        sub_0a71ca0(&ret, NULL, 0, 0xeab205f0, receiver, receiverId,
                    &param0, &param1, &param2, &param3);
    }
}

static bool g_16e18ec;
// @func 0x00939f90
static bool sub_0939f90(Unk_DMenuItem*,I32 message)
{
    if (message==4) {
        g_16e18ec=!g_16e18ec;
        for (void** p=sub_09393a0();*p;++p) {
            void* draw=sub_07e0050(ClothAt<Process*>(*p,0x4e0));
            if (g_16e18ec) sub_0acf840(draw,-1);
            else sub_0acfc90(draw,-1);
        }
    }
    return g_16e18ec;
}

static inline void ClothToggle(Unk_DMenu* menu,const char* label,U32 offset)
{
    auto* item=(Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(item,label,(bool*)(g_16e18f0+offset));
    sub_0a2dcc0(menu,item);
}

// @func 0x00939d20
void sub_0939d20(Unk_DMenu* menu)
{
    ClothToggle(menu,"Enable Joint Debug",0x158);
    auto* item=(Unk_DMenuItem*)operator new(0xc8);
    sub_0a2ae00(item," Joint Index",sub_0a29e90,3,"%d",(I32*)(g_16e18f0+0x15c),0);
    sub_0a2b040(item,0,65535);
    sub_0a2b0a0(item,10,1);
    sub_0a2dcc0(menu,item);
}

// @func 0x00939de0
void sub_0939de0(Unk_DMenu* menu)
{
    ClothToggle(menu,"Enable Cloth",0);
    ClothToggle(menu,"Debug Draw Cloth",5);
    auto* item=(Unk_DMenuItem*)operator new(0xa0);
    sub_0a2c830(item,"Hide Cloth",sub_0939f90,0,0);
    sub_0a2dcc0(menu,item);
    ClothToggle(menu,"Debug Draw Cloth Colliders",6);
    ClothToggle(menu,"  Draw Colliders On Top",7);
    ClothToggle(menu,"  Draw This Frame's Colliders",8);
    ClothToggle(menu,"  Draw Last Frame's Colliders",9);
    ClothToggle(menu,"Print Cloth Residuals",10);
    ClothToggle(menu,"Show Cloth Perf Stats",11);
}

// @func 0x0093a950
void ClothReleaseBuffers()
{
    for (I32 i=g_16e18e8-1;i>=0;--i) {
        auto* info=&g_16d9040[i];
        RECON_ASSERT(info->m_bufferCount>0,"pReleaseInfo->m_bufferCount > 0",
                     CLOTH_FILE,"ClothReleaseBuffers",0x50c);
        auto* frame=sub_09b1e60(info->m_frameNumber);
        RECON_ASSERT(info->m_frameNumber==ClothAt<U64>(frame,0),
                     "pReleaseInfo->m_frameNumber == pRenderFrameParams->m_frameNumber",
                     CLOTH_FILE,"ClothReleaseBuffers",0x50f);
        sub_09b1f00();
        if (!ClothAt<U64>(frame,0x9d8)) continue;
        for (I32 j=0;j<info->m_bufferCount;++j) sub_0b43570(&info->m_buffers[j]);
        g_1a53a70.UnmapComputeQueue((Unk_ComputeQueue*)&info->field_200);
        sub_0b2d450((void**)&info->field_200);
        if (info->field_218) sub_0c81070(info->field_218);
        I32 last=g_16e18e8-1;
        *info=g_16d9040[last];
        g_16d9040[last].m_bufferCount=0;
        g_16d9040[last].m_frameNumber=0;
        g_16e18e8=last;
    }
}

static inline void CopyClothSettings(void* cloth)
{
    if (!cloth) return;
    void* src=ClothAt<void*>(cloth,0x150);
    if (!src) return;
    U64 a=ClothAt<U64>(src,0x18);
    ClothAt<U32>(g_16e18f0,0x5c)=(U32)a;
    // Q14: +0x20 is read after the first store, in the original's load order.
    U64 b=ClothAt<U64>(src,0x20);
    ClothAt<U32>(g_16e18f0,0x80)=(U32)b;
    ClothAt<U32>(g_16e18f0,0x78)=(U32)(a>>32);
    ClothAt<U32>(g_16e18f0,0xb4)=ClothAt<U32>(src,0x14);
    ClothAt<U32>(g_16e18f0,0xb0)=ClothAt<U32>(src,0x10);
    ClothAt<U32>(g_16e18f0,0x84)=(U32)(b>>32);
}

// @func 0x0093ab30
void sub_093ab30(void* item)
{
    if (!g_16e18f0[0x16]) CopyClothSettings(ClothAt<void*>(item,0x10));
}

// @func 0x0093a880
void sub_093a880()
{
    if (!g_16e18f0[0] || g_1524d10[0x2e]) return;
    ClothReleaseBuffers();
    g_16e18f0[0x199]=0;
    GetProcessDeltaTime();
    auto* state=(U8*)g_1524a70.field_20;
    if (!state[0x17] || state[0x1a] || ClothAt<float>(g_1524a70.field_18,0x60)==0)
        g_16e18f0[0x198]=0;
    if (!g_16e18f0[0x16]) CopyClothSettings(ClothAt<void*>(g_16e18f0,0x178));
}


#include "unk/msg.h"
void* operator new[](size_t);
alignas(16) U8 g_16e18f0[0x1a0];
Unk_ClothReleaseInfo g_16d9040[64];
Unk_ProcessHandle g_16e1a90[64];
volatile int64_t g_16e1e90;
U8 g_16e1eb0[0x38];
uint64_t g_16e1ea0;

// @func 0x0093a2c0
void sub_093a2c0()
{
    for (auto& h:g_16e1a90) {
        Process* owner=HandleToProcess(h);
        if (!owner || !CompositeBodyOf(owner)) continue;
        U32 n=CompositeBodyOf(owner)->field_38;
        for (U32 j=0;j<n;++j) sub_08f20d0(sub_091a360(CompositeBodyOf(owner),j));
    }
}

// @func 0x0093a040
void sub_093a040(void* cloth)
{
    if (ClothAt<int>(g_16e18f0,0x20)==4) return;
    auto mesh=[cloth]() { return ClothAt<U8*>(ClothAt<void*>(cloth,0x150),0x48); };
    if (!ClothAt<U16>(mesh(),0x22)) return;
    ScopedTempAllocator temp("",0,"");
    sub_0aa82a0(0);
    if (ClothAt<int>(g_16e18f0,0x20)==1) {
        void* vertices=operator new[](16u*ClothAt<U16>(mesh(),0x26));
        sub_08f3540(cloth,vertices);
    }
    int index=ClothAt<int>(g_16e18f0,0x24);
    U32 triangles=ClothAt<U16>(mesh()+48*index,0x22);
    Unk_AllocContext ctx={11};
    sub_0c811e0(triangles*48,&ctx);
    auto* indices=(U32*)sub_0c811e0(triangles*12,&ctx);
    for (U32 i=0;i<triangles*3;++i) indices[i]=i;
    // The remaining counted loops have no observable body in this build.
}

// @func 0x0093aca0
void sub_093aca0(U8* cfg)
{
    const U8 first[]={1,1,0,0,1,0,0,0,1,0,0};
    const U8 next[]={0,1,0,1,1,0,0,0,0,1,0,1,0,0,1,0,0,0};
    memcpy(cfg,first,sizeof(first));
    memcpy(cfg+12,next,sizeof(next));
    auto ints=[cfg](int off,int a,int b,int c,int d) {
        const int group[]={a,b,c,d};
        memcpy(cfg+off,group,16);
    };
    auto floats=[cfg](int off,float a,float b,float c,float d) {
        _mm_storeu_ps((float*)(cfg+off),_mm_setr_ps(a,b,c,d));
    };
    ints(0x20,0,0,-1,20);
    ClothAt<int>(cfg,0x30)=20;
    ClothAt<float>(cfg,0x34)=2.5f;
    floats(0x38,.001f,.1f,2.8f,1);
    ClothAt<float>(cfg,0x48)=.012f;
    ClothAt<float>(cfg,0x4c)=1.f/180.f;
    ClothAt<int>(cfg,0x50)=10;
    ClothAt<int>(cfg,0x54)=60;
    floats(0x58,9.8f,1,7,5);
    floats(0x68,15,5,.2f,5);
    floats(0x78,.2f,1,0,1);
    floats(0x88,1,1.1f,.03f,0);
    floats(0x98,1,1000,.03f,0);
    floats(0xa8,0,0,.3f,.3f);
    floats(0xb8,0,.5f,0,0);
    ClothAt<float>(cfg,0xc8)=ClothAt<float>(cfg,0xcc)=10000.f;
    ClothAt<int>(cfg,0xd0)=3;
    ClothAt<int>(cfg,0xd4)=128;
    ClothAt<int>(cfg,0xd8)=1024;
    ClothAt<float>(cfg,0xdc)=.0001f;
    ClothAt<float>(cfg,0xe0)=.0000001f;
    ints(0xe4,1,1,0,1);
    ClothAt<int>(cfg,0xf4)=1;
    ClothAt<int>(cfg,0xf8)=5;
    ClothAt<int>(cfg,0xfc)=10;
    ClothAt<float>(cfg,0x100)=ClothAt<float>(cfg,0x104)=1;
    ints(0x108,90,20,5,6);
    ClothAt<int>(cfg,0x118)=2;
    ClothAt<int>(cfg,0x11c)=100;
    floats(0x120,2500,1,15,295);
    ClothAt<float>(cfg,0x130)=10;
    ClothAt<float>(cfg,0x134)=2;
    floats(0x138,.4f,1,.0002f,.00001f);
    cfg[0x148]=0;
    ClothAt<int>(cfg,0x14c)=ClothAt<int>(cfg,0x150)=0;
    ClothAt<float>(cfg,0x154)=1;
    cfg[0x158]=0;
    ClothAt<int>(cfg,0x15c)=0;
    ClothAt<float>(cfg,0x160)=2;
    cfg[0x168]=cfg[0x169]=cfg[0x16b]=0;
    cfg[0x16a]=1;
    floats(0x170,0,0,0,0);
    ClothAt<int>(cfg,0x180)=0;
}

// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
// @func 0x0093aee0 sym=_GLOBAL__sub_I_cloth.cpp
struct InitCloth {
    InitCloth() {
        for (auto& info:g_16d9040) {
            memset(&info,0,0x214);
            info.field_218=NULL;
        }
        sub_093aca0(g_16e18f0);
        for (auto& h:g_16e1a90) { h.m_pRec=NULL; h.m_id=0; }
        __atomic_exchange_n(&g_16e1e90,0,__ATOMIC_SEQ_CST);
        ClothAt<U64>(g_16e1eb0,0x28)=0;
        g_16e1ea0=0;
        ClothAt<U32>(g_16e1eb0,0x30)=0;
    }
} s_initCloth;
}  // namespace


#include "unk/anim-layer.h"

static inline void ClothInt(Unk_DMenu* menu,const char* name,I32* addr,
                            int lo=1,int hi=100,int step=5,int fine=1)
{
    auto* item=(Unk_DMenuItem*)operator new(0xc8);
    sub_0a2ae00(item,name,sub_0a29e90,3,"%d",addr,0);
    sub_0a2b040(item,lo,hi);
    sub_0a2b0a0(item,step,fine);
    sub_0a2dcc0(menu,item);
}

// @func 0x009396e0
void sub_09396e0(Unk_DMenu* menu)
{
    U8* cfg=g_16e18f0;
    ClothToggle(menu,"Enable New Update",1);
    ClothToggle(menu," Enable Gpu",2);
    ClothToggle(menu," Enable Gpu Test",3);
    ClothToggle(menu," Enable Gpu Single Shader",4);
    ClothToggle(menu,"Disable Emergency Reboot",12);
    ClothToggle(menu,"Reboot On Initialize",13);
    ClothInt(menu,"FMA Preroll Frames",(I32*)(cfg+0x11c),10,1000,60,10);
    ClothToggle(menu,"Enable Drape Solver",0x11);
    ClothToggle(menu,"Force Emergency Reboot",0x199);
    ClothToggle(menu,"Force Drape Solve",0x198);
    auto* item=(Unk_DMenuItem*)operator new(0xc8);
    sub_0a2b960(item,"Substep Time",sub_0a2bbd0,4,"%.4f",(float*)(cfg+0x48));
    sub_0a2bc70(item,.001f,.04f);
    sub_0a2bce0(item,.001f,.0001f);
    sub_0a2dcc0(menu,item);
    ClothToggle(menu,"Long range unstretch",0x1a);
    ClothToggle(menu," Compute test",0x1b);
    ClothInt(menu,"Unstretch Iters",(I32*)(cfg+0xd0));
    ClothInt(menu,"Collide Inner Loop Iters",(I32*)(cfg+0xf0),0);
    ClothInt(menu,"Collide Outer Loop Iters",(I32*)(cfg+0xf4));
    ClothInt(menu,"Collide Subdivisions",(I32*)((U8*)g_1524a70.field_00+0x2f78));
    struct Opt { const char* label; int value; };
    static const Opt unstretch[]={{"None",0},{"Gauss-Seidel",2},{"Gauss-Seidel, Limit",4},
        {"Gauss-Seidel, Limit (Scalar)",5},{"Chain",9},{}};
    static const Opt integrate[]={{"Euler 2",1},{"Backwards Euler",2},{}};
    item=(Unk_DMenuItem*)operator new(0xc0);
    sub_0a29d30(item,"Unstretch Mode",unstretch,sub_0a29e90,(U64)(cfg+0x110),0,0);
    sub_0a2dcc0(menu,item);
    item=(Unk_DMenuItem*)operator new(0xc0);
    sub_0a29d30(item,"Integrate Mode",integrate,sub_0a29e90,(U64)(cfg+0x118),0,0);
    sub_0a2dcc0(menu,item);
}

static inline void ClothBufferAddress(U32* descriptor,U64 address)
{
    descriptor[0]=(U32)address;
    descriptor[1]=(descriptor[1]&0xfffff000u)|((address>>32)&0xfff);
}

// @func 0x0093a3e0
void OutputClothJoints()
{
    bool labels=g_16e18f0[1] && g_16e18f0[2];
    for (U32 i=0;i<64;i++) {
        Process* owner=HandleToProcess(g_16e1a90[i]);
        if (!owner || !CompositeBodyOf(owner)) continue;
        U32 count=CompositeBodyOf(owner)->field_38;
        if (!count) continue;
        auto* cache=(Unk_AnimDataSub28*)sub_09f8930(sub_07dcc00((NdGameObject*)owner));
        void* anim=sub_07dea90(owner);
        auto& ptr=ClothAt<U32*>(anim,0x130);
        auto& num=ClothAt<U32>(anim,0x138);
        RECON_ASSERT(!ptr && !num,"pAnimData->m_pClothSkinningBoneMatsLabels == NULL && pAnimData->m_numClothSkinningBoneMatsLabels == 0",
                     CLOTH_FILE,"OutputClothJoints",0x41e);
        if (labels) {
            Unk_AllocContext ctx={0x31};
            ptr=(U32*)operator new[]((U64)count*8,&ctx,8);
            num=count;
        }
        for (U32 j=0;j<count;j++) {
            auto* cloth=(Unk_ClothBody*)sub_091a360(CompositeBodyOf(owner),j);
            if (labels) {
                // [V 0x93a59a..a5a9] r15 is the owner slot. This assumes i < count.
                ptr[2*i]=~0u;
                ptr[2*i+1]=0xfadedbad;
            }
            if (!ClothAt<void*>(ClothAt<void*>(cloth,0x150),0xa0)) continue;
            sub_08f0ea0(cloth);
            void* mats=ClothAt<void*>(anim,0x108);
            ClothBufferAddress(ClothAt<U32*>(cloth,0x8a0),(U64)mats);
            U32 slot=ClothAt<U64>(cloth,0x9f0)%5;
            ClothBufferAddress(ClothAt<U32*>(cloth,0x8c0),ClothAt<U64>(cloth,0x4b8+8*slot));
            __m128 identity[4]={{1,0,0,0},{0,1,0,0},{0,0,1,0},{0,0,0,1}};
            sub_08f2150(cloth,1,cloth,identity,0.f);
            if (ClothAt<void*>(ClothAt<void*>(cloth,0x150),0xa0))
                sub_08f0590(cloth,mats,sub_09f6910(cache));
            sub_08f0f50(cloth);
        }
    }
}
