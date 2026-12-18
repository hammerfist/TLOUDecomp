// Reconstruction of TU 2 (0x7e90..0xb6f4, 41 functions).
// Original path (string in the image):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/common-allocator.cpp
// Reconstructed functions include a vtable destructor thunk, an unreferenced
// bare return, and the small function called directly by SystemInit.
//
// Build: 0x80f0 and 0x98e0 compile as MATCH*; no behavioral verification.

#include "unk/startup.h"
#include "unk/corelib-memory.h"

// @func 0x000080f0
// Vtable destructor thunk: forwards the receiver to the allocator base
// destructor. The vtable slot at 0x14f43f8 and tail target 0xc7e2e0 identify it.
void sub_00080f0(void *self)
{
    sub_0c7e2e0(self);
}

// @func 0x000099f0
// Bare return; no callers or table references identify a role.
void sub_00099f0(void)
{
}

// @func 0x00009a10
// Bare return; no callers or table references identify a role.
void sub_0009a10(void)
{
}

// @func 0x00009ae0
// Bare return; no callers or table references identify a role.
void sub_0009ae0(void)
{
}

// @func 0x0000a5c0
// Shared vtable entry: returns the integer value zero. The receiver is unused.
uint32_t sub_000a5c0(void *self)
{
    (void)self;
    return 0;
}

// @func 0x0000a730
// Shared allocator vtable slot +0xa0: integer zero, receiver unused.
uint32_t sub_000a730(void *self)
{
    (void)self;
    return 0;
}

// @func 0x0000a740
// Shared allocator vtable slot +0xa8: false, with all arguments unused.
bool sub_000a740(void *self, void *p, uint32_t subTag)
{
    (void)self;
    (void)p;
    (void)subTag;
    return false;
}

// @func 0x0000a750
// Shared allocator vtable slot +0xb0: 64-bit zero, receiver unused.
uint64_t sub_000a750(void *self)
{
    (void)self;
    return 0;
}

// @func 0x0000a760
// Shared allocator vtable slot +0xc0: no-op.
void sub_000a760(void *self)
{
    (void)self;
}

// @func 0x0000a770
// Shared allocator vtable slot +0xc8: no-op.
void sub_000a770(void *self)
{
    (void)self;
}

// @func 0x0000a780
// Bare return referenced by three allocator vtable slots; role unresolved.
void sub_000a780(void *self)
{
    (void)self;
}

// @func 0x00009a00
// Bare return. The sole observed caller passes a 32-bit value from sub_0c7d010;
// its role and signedness are unresolved.
void sub_0009a00(uint32_t a1)
{
    (void)a1;
}

// @func 0x000098e0
// Two instructions: 'lea rdi, [g_15650f0]; jmp sub_0c7e4c0'.  The callee's
// assert text names it 'MakeThreadSafe'.
void sub_00098e0(void)
{
    MakeThreadSafe(&g_15650f0);   // tail call
}

#include "../corelib/memory/allocator-heap.h"
#include "../corelib/memory/allocator-pool.h"
#include "unk/assert.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>
using Pool2=Unk_AllocatorPool_14f47b0;
using Base2=Unk_Allocator_14f44d8;
extern unsigned char g_1556320[];
static bool g_15659ca;   // TU-owned: read directly (cmp byte [rip + g]) [V 0x955b]
static Base2* alloc2(uint32_t addr) { return (Base2*)(g_1556320+(addr-0x1556320)); }
static Pool2* pool2(uint32_t addr) { return (Pool2*)alloc2(addr); }
static Base2* lookup2(uint32_t id) {
    Unk_AllocContext c={id};
    return (Base2*)sub_0c7d170(&c);
}
static void reg2(uint32_t id,Base2* a) {
    Unk_AllocContext c={id};
    RegisterAllocator(&c,(Unk_Allocator*)a);
}

// @func 0x00007e90
void sub_0007e90() {
    for(int i=23;i>=0;--i) {
        auto slot=g_1556320+512*i;
        ((Pool2*)(slot+0x130))->Pool2::~Pool2();
        ((AllocatorHeap*)(slot+0x30))->AllocatorHeap::~AllocatorHeap();
    }
}

// @func 0x000081c0
void sub_00081c0() {
    static const uint32_t addresses[]={
        0x1559970,0x1559a70,0x1559b70,0x1559c70,0x1559d40,0x1562580,0x1562a00,
        0x1564080,0x1564180,0x1564280,0x1564380,0x1564480,0x1564580,0x1564680,
        0x1564780,0x1564880,0x1564980,0x1564a50,0x1564b50,0x1564c20,0x1564cf0,
        0x1564df0,0x1564ff0,0x15650f0,0x15651c0,0x1565290,0x1565360,0x15655e0,
        0x1565510,0x1563300,0x1563780,0x1563c00,0x1562e80,0x15656b0,0x15657b0,0x15658b0
    };
    for(auto addr:addresses) alloc2(addr)->SetTracker(nullptr);
    for(int i=0;i<24;++i) {
        auto slot=g_1556320+i*512;
        auto type=*(uint32_t*)slot;
        if(type<2) ((Base2*)(slot+0x30+type*256))->SetTracker(nullptr);
    }
}

// @func 0x000092a0
void sub_00092a0() {
    auto bind=[](uint32_t addr,Unk_MemoryArea_8018* (*area)()) {
        auto p=sub_0c7ba60(area());
        sub_0c7ec20((Unk_Allocator*)alloc2(addr),p,uint64_t(sub_0c7bfc0(area()))<<20);
    };
    bind(0x1559970,sub_0c7d230);
    bind(0x1559a70,sub_0c7d240);
    bind(0x1559b70,sub_0c7d250);
}
static void bindPool2(uint32_t id,Pool2* pool,void* mem,uint32_t size) {
    pool->Pool2::vf_e0(mem,size);
    MakeThreadSafe((Unk_c7e4c0_this*)pool);
    reg2(id,pool);
}

// @func 0x00009350
void sub_0009350(void* mem,uint32_t size) { bindPool2(20,pool2(0x1564980),mem,size); }

// @func 0x00009980
void sub_0009980(void* mem,uint32_t size) { bindPool2(21,pool2(0x15651c0),mem,size); }

// @func 0x00009950
void sub_0009950() { reg2(20,nullptr); pool2(0x1564980)->Pool2::vf_10(); }

// @func 0x000099c0
void sub_00099c0() { reg2(21,nullptr); pool2(0x15651c0)->Pool2::vf_10(); }

// @func 0x000094c0
void sub_00094c0() {
    auto p=sub_0c814f0(sub_0c7d010(84),84);
    pool2(0x1564b50)->vf_e0(p,sub_0c7d010(84));
    alloc2(0x1564b50)->sub_0c7e5f0(false);
    for(int i=0;i<3;i++) alloc2(0x1564cf0+256*i)->sub_0c7e5f0(false);
}

// @func 0x00009550
void sub_0009550() {
    if(g_15659ca) for(uint64_t i=0;i<67;i++) if(auto a=lookup2(i)) a->vf_40();   // 64-bit counter (inc rbx)
}

// @func 0x000098f0
void sub_00098f0() {
    sub_00081c0();
    for(unsigned i=0;i<67;i++) {
        if(auto a=lookup2(i)) a->vf_10();
        if(i!=42) reg2(i,nullptr);
    }
}
static bool firstPool2(void* p) {
    for(unsigned i=0;i<67;i++) if(auto a=lookup2(i)) return a->vf_68(p);
    return false;
}

// @func 0x00009a20
bool sub_0009a20(void* p) { return firstPool2(p); }

// @func 0x00009a80
bool sub_0009a80(void* p) { return firstPool2(p); }

void* sub_0c810b0(size_t,uint32_t);
uint8_t* sub_09b1f00();
int64_t sub_09b2000();
bool sub_09b2010(int64_t);
void sub_0c823f0(uint32_t);
struct DeferredPool2 {
    struct Entry { void* ptr; const char* file; int line; const char* func; };
    struct Ring { int head,tail,count,pad; Entry* entries; int cap; };
    unsigned char base[0xd0];
    Ring ring[4];
    int64_t frame[4];
    Entry* storage;
    uint64_t pad;
    int64_t lock;
    void enter() {
        for(unsigned n=1;;++n) {
            if(!__atomic_load_n(&lock,__ATOMIC_RELAXED) && __sync_bool_compare_and_swap(&lock,0,-1)) break;
            if(n>10000) sub_0c823f0(1);
            __builtin_ia32_pause();
        }
        __builtin_ia32_lfence();
    }
    void leave() {
        __builtin_ia32_sfence();
        __atomic_exchange_n(&lock,0,__ATOMIC_SEQ_CST);
    }
};
static_assert(offsetof(DeferredPool2,lock)==0x180,"lock");

// @func 0x00009390
void sub_0009390(DeferredPool2* p,void* mem,uint64_t size) {
    p->storage=(DeferredPool2::Entry*)sub_0c810b0(0x200000,8);
    for(int i=0;i<4;i++) {
        auto& r=p->ring[i];
        r.head=r.tail=r.count=0;
        r.entries=p->storage+i*16384;
        r.cap=16384;
        p->frame[i]=-1;
    }
    ((Pool2*)p)->Pool2::vf_e0(mem,size);
}
extern void* vt_1474048[];

// @func 0x00008100
void sub_0008100(DeferredPool2* p) {
    *(void***)p=vt_1474048+2;
    if(p->storage) { ::operator delete[](p->storage); p->storage=nullptr; }
    for(auto& r:p->ring) r.head=r.tail=r.count=0;
    ((Pool2*)p)->Pool2::~Pool2();
}

// @func 0x0000a3a0
void sub_000a3a0(DeferredPool2* p) { sub_0008100(p); ::operator delete(p); }

// @func 0x0000a470
void sub_000a470(DeferredPool2* p) {
    p->enter();
    for(int i=0;i<4;i++) {
        if(p->frame[i]<0 || !sub_09b2010(p->frame[i])) continue;
        auto& r=p->ring[i];
        while(r.count>0) {
            auto& e=r.entries[r.head];
            --r.count;
            if(++r.head>=r.cap) r.head-=r.cap;
            ((Pool2*)p)->Pool2::vf_58(e.ptr,e.file,e.line,e.func);
        }
        p->frame[i]=-1;
    }
    p->leave();
}

// @func 0x0000a5d0
void sub_000a5d0(DeferredPool2* p,void* ptr,const char* file,int line,const char* func) {
    auto cur=sub_09b1f00();
    auto frame=cur?*(int64_t*)cur:sub_09b2000();
    if(frame<0) frame=0;
    p->enter();
    p->frame[frame&3]=frame;
    auto& r=p->ring[frame&3];
    if(r.count<r.cap) {
        ++r.count;
        r.entries[r.tail]={ptr,file,line,func};
        if(++r.tail==r.cap) r.tail=0;
    }
    p->leave();
}

// @func 0x0000a6f0
bool sub_000a6f0() {
    RECON_ASSERT(false,"0","../../shared/src\\corelib/memory/memory.h","IsPtrInDoubleFrameRange",0x8e);
    return false;
}
#include "unk/level.h"
#include "unk/ndlib-memory.h"
#include "unk/ndlib-io.h"
void sub_0a52c40(Unk_PackageMgr*,U32);
void DumpStats(void*);
void DumpCsvStats(void*);
extern unsigned char g_1820740[];
void sub_07a2e60();
void sub_0a4ed60(U32);
void sub_0a4efa0();

// @func 0x0000a2e0
bool sub_000a2e0(Unk_DMenuItem*,int msg) { if(msg==4) sub_0a52c40(&g_1754d68,13); return true; }

// @func 0x0000a300
bool sub_000a300(Unk_DMenuItem*,int msg) { if(msg==4) DumpStats(g_1820740); return true; }

// @func 0x0000a320
bool sub_000a320(Unk_DMenuItem*,int msg) { if(msg==4) DumpCsvStats(g_1820740); return true; }

// @func 0x0000a340
bool sub_000a340(Unk_DMenuItem*,int msg) { if(msg==4) sub_07a2e60(); return true; }

// @func 0x0000a360
bool sub_000a360(Unk_DMenuItem*,int msg) { if(msg==4) sub_0a4ed60(1); return true; }

// @func 0x0000a380
bool sub_000a380(Unk_DMenuItem*,int msg) { if(msg==4) sub_0a4efa0(); return true; }
extern bool g_15659c0[10],g_15659cb,g_15659cc,g_15659cd;
extern bool g_1754d28,g_1757af3,g_153d920,g_1757b38,g_15678d8;
extern unsigned char g_181a770[];
extern int g_153d924;

// @func 0x00009af0
Unk_DMenu* sub_0009af0() {
    memset(g_15659c0,0,10);
    g_15659cc=g_15659cd=false;
    auto menu=[](const char* name) {
        auto m=(Unk_DMenu*)::operator new(0xb0);
        sub_0a2d900(m,name,0,0);
        return m;
    };
    auto item=[](size_t bytes=0xa0) {return (Unk_DMenuItem*)::operator new(bytes);};
    auto m=menu("Memory");
    auto toggle=[&](Unk_DMenu* parent,const char* name,bool* p) {
        auto it=item();
        sub_0a29830(it,name,p);
        sub_0a2dcc0(parent,it);
    };
    auto separator=[&](Unk_DMenu* parent) {
        auto it=item(0x90);
        sub_0a29510(it);
        sub_0a2dcc0(parent,it);
    };
    toggle(m,"Display Physical Memory Stats",g_15659c0);
    toggle(m,"Display IO Memory Stats",g_15659c0+1);
    toggle(m,"Display IO Level Memory Stats (Brief)",g_15659c0+2);
    toggle(m,"Display Tagged Heap Memory Stats",g_15659c0+3);
    toggle(m,"Display Global Memory Stats",g_15659c0+4);
    toggle(m,"Display Debug Memory Stats",g_15659c0+6);
    toggle(m,"Display VRAM Memory Manager Stats",g_15659c0+5);
    toggle(m,"Display Render Memory Stats",&g_15659cc);
    toggle(m,"Display Thread Command Buffers Stats",&g_15659cd);
    separator(m);
    toggle(m,"Display Level Memory",g_15659c0+7);
    toggle(m,"Draw loading heap",&g_1754d28);
    toggle(m,"Display Background Level Stats",g_15659c0+9);
    toggle(m,"Display Level VRAM Stats",g_15659c0+8);
    separator(m);
    auto dump=menu("Dump Allocations");
    static const struct { const char* name; U64 value; } choices[]={
        {"None",0},{"Address",1},{"File",2},{"Size",3},{nullptr,0}
    };
    auto sort=item(0xc0);
    sub_0a29d30(sort,"Sort Method",choices,sub_0a29e90,(U64)&g_153d924,0,0);
    sub_0a2dcc0(dump,sort);
    separator(dump);
    for(unsigned i=0;i<67;i++) {
        auto a=lookup2(i);
        if(a && a->field_38) toggle(dump,a->field_38->vf_70(),(bool*)a+8);
    }
    auto link=item();
    sub_0a2cdc0(link,"Dump Allocations...",dump,nullptr,0);
    sub_0a2dcc0(m,link);
    auto action=[&](const char* name,Unk_DMenuCallback cb) {
        auto it=item();
        sub_0a2c830(it,name,cb,0,0);
        sub_0a2dcc0(m,it);
    };
    action("Dump Level stats",sub_000a2e0);
    action("Dump Texture stats",sub_000a300);
    action("Dump Texture stats (CSV)",sub_000a320);
    action("Dump Login Memory Stats",sub_000a340);
    action("Dump Loading Heap Page Info",sub_000a360);
    action("Dump Loading Heap Page Allocations (CSV)",sub_000a380);
    toggle(m,"Display Loading Heap Details",&g_1757af3);
    toggle(m,"Dump Allocations Contains Individual Size Prints (Slower!)",&g_153d920);
    separator(m);
    toggle(m,"Enable Heap Check",&g_15659ca);
    toggle(m,"Enable Memory Tracking",(bool*)&g_1b5e3d0+5);
    toggle(m,"Print Allocs On New High Water Mark",&g_15659cb);
    toggle(m,"Enable Loading Heap Validation",&g_1757b38);
    toggle(m,"Enable Texture Validation",(bool*)g_181a770+0x7c6);
    toggle(m,"Constant Flush Random High Mips",(bool*)g_181a770+0x7c5);
    separator(m);
    toggle(m,"Disable Vox IGC pre-cache",&g_15678d8);
    return m;
}
// The retail module enumerator (0xc7ff00) returns zero unconditionally.

// @func 0x000095a0
void sub_00095a0() {
    auto info=(uint32_t*)sub_0c7cc50();
    puts("Memory");
    auto report=[&](const char* label,int i) { printf("%-22s : %7.2f MB\n",label,info[i]/1048576.f); };
    report("OS Memory",6);
    report("Code And Static Data",2);
    report("Loaded PRX Usage",4);
    sub_0c7ff00();
    auto range=[](const char* name,Unk_MemoryArea_8018* area) {
        auto size=sub_0c7bfc0(area);
        auto p=(uintptr_t)sub_0c7ba60(area);
        printf("%-22s: %7.2f MB - [%p - %p]\n",name,(double)size,(void*)p,(void*)(p+((uint64_t)size<<20)-1));
    };
    range("Retail Cpu Mem",sub_0c7d230());
    range("Retail Gpu Mem",sub_0c7d240());
    range("Debug Cpu Mem",sub_0c7d260());
    range("Debug Gpu Mem",sub_0c7d270());
    report("Unmapped Mem",7);
    puts("");
}
inline void* operator new(size_t,void* p) noexcept {return p;}
extern "C" int __cxa_atexit(void(*)(void*),void*,void*);

void ctorTag2(void*) __asm__("_ZN19TaggedHeapAllocatorC1Ev");
void initTag2(void*,Unk_TaggedHeap*,I64,U64,U64) __asm__("_ZN19TaggedHeapAllocator4InitEP14Unk_TaggedHeaplmm");
static void teardown2(void(*fn)(void*),void* p) { __cxa_atexit(fn,p,&g_1520448); }
static void makeHeap(U32 addr,const char* name) {
    auto h=new(alloc2(addr)) AllocatorHeap(name);
    teardown2([](void* p){ ((AllocatorHeap*)p)->AllocatorHeap::~AllocatorHeap(); },h);
}
static void makePool(U32 addr,const char* name) {
    auto a=new(alloc2(addr)) Pool2(name);
    if(addr!=0x1565360) {
        teardown2([](void* p){ ((Pool2*)p)->Pool2::~Pool2(); },a);
        return;
    }
    auto p=(DeferredPool2*)a;
    *(void***)p=vt_1474048+2;
    for(auto& q:p->ring) q={};
    for(auto& f:p->frame) f=-1;
    p->storage=nullptr;
    __atomic_exchange_n(&p->lock,0,__ATOMIC_SEQ_CST);
    *(I64*)((U8*)p+0x190)=0;
    *(I64*)((U8*)p+0x1a0)=-1;
    teardown2([](void* p){ sub_0008100((DeferredPool2*)p); },p);
}
static void makeTagged(U32 addr) {
    auto p=(Unk_TaggedHeap*)alloc2(addr);
    sub_0c64dd0(p);
    teardown2([](void* p){sub_0c662c0((Unk_TaggedHeap*)p);},p);
}
static void makeTagAllocator(U32 addr,const char*) {
    ctorTag2(alloc2(addr));
    teardown2(sub_00080f0,alloc2(addr));
}
#define ALLOCATOR_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/common-allocator.cpp"
struct Slot2 {
    U32 kind;
    const char* name;
    U32 map,context;
    const char* file;
    U32 line;
    U8 pad[12],heap[256],pool[208];
    Base2* allocator() {
        return kind==0?(Base2*)heap:kind==1?(Base2*)pool:nullptr;
    }
};
static_assert(sizeof(Slot2)==512,"setup");

// @func 0x0000a790 sym=_Z11sub_000a790v
void sub_000a790() {
    static const struct { U32 kind; const char* name; U32 map,context; } entries[]={
        {0,"Menu",0x4a,0x13},
        {0,"Script Data",0x67,0x12},
        {0,"Align Cache",0x28,0x2b},
        {0,"Water",0x89,0x28},
        {0,"IK Data",0x41,0x2d},
        {0,"Render Globals",0x5a,0x36},
        {0,"Const Buffer Mgr",0x31,0x37},
        {0,"Package Page Hdrs",0x50,0x38},
        {0,"NPC Globals",0x4c,0x39},
        {0,"HUD",0x3f,0x3a},
        {1,"Dev Menu (Low Mem)",0x33,0x3b},
        {0,"Process Mgr",0x57,0x3c},
        {0,"Vox Tables",0x2d,0x1a},
        {0,"Player Globals",0x75,0x3d},
        {0,"Audio Effects",0x2e,0x1b},
        {0,"ARM Work Data",0x2b,0x1c},
        {0,"Physics Persistent",0x55,0x1e},
        {0,"Particle Desc",0x51,0x23},
        {0,"Particle Manager",0x52,0x24},
        {0,"Particle Runtime",0x53,0x25},
        {0,"Debug audio.bin",0x91,0x18},
        {0,"Debug vox.bin",0x92,0x19},
        {1,"Debug DMENU",0x9a,0xa},
        {0,"Movie Player",0x77,0x16},
    };
    for(int i=0;i<24;i++) {
        auto& s=((Slot2*)g_1556320)[i];
        auto& d=entries[i];
        s.kind=d.kind;
        s.name=d.name;
        s.map=d.map;
        s.context=d.context;
        s.file="";
        s.line=0;
        new(s.heap) AllocatorHeap(nullptr);
        new(s.pool) Pool2(nullptr);
    }
    teardown2([](void*){sub_0007e90();},nullptr);
    makeHeap(0x1559970,"CPU Mem");
    makeHeap(0x1559a70,"GPU Mem");
    makeHeap(0x1559b70,"Flex Mem");
    makePool(0x1559c70,"Dev Mem");
    makePool(0x1559d40,"Wrapped Malloc");
    makeTagged(0x1559e80);
    makeTagged(0x155e200);
    makeTagAllocator(0x1562580,"Single Game Frame");
    makeTagAllocator(0x1562a00,"Double Game Frame");
    makeTagAllocator(0x1562e80,"Single Render Frame");
    makeTagAllocator(0x1563300,"Game To Gpu Ring");
    makeTagAllocator(0x1563780,"Render To Gpu Ring");
    makeTagAllocator(0x1563c00,"Render Resource Ring");
    makeHeap(0x1564080,"Render Target");
    makeHeap(0x1564180,"Render Target Heap");
    makeHeap(0x1564280,"Render Buffer");
    makeHeap(0x1564380,"VRAM");
    makeHeap(0x1564480,"VRAM Render Target");
    makeHeap(0x1564580,"VRAM Ambient Cubemap");
    makeHeap(0x1564680,"VRAM Texture");
    makeHeap(0x1564780,"VRAM Shader");
    makeHeap(0x1564880,"VRAM Misc");
    makePool(0x1564980,"Network");
    makeHeap(0x1564a50,"Debug Triple Buffer");
    makePool(0x1564b50,"Physics");
    makePool(0x1564c20,"Physics Overflow");
    makeHeap(0x1564cf0,"Physics Single Frame");
    makeHeap(0x1564df0,"Physics Double Frame");
    makeHeap(0x1564ef0,"Physics Debug Single Frame");
    makeHeap(0x1564ff0,"screenshoot buffer");
    makePool(0x15650f0,"Lipsync");
    makePool(0x15651c0,"Network Process");
    makePool(0x1565290,"Ndgi");
    makePool(0x1565360,"RenderPool");
    makePool(0x1565510,"LanguageTOC");
    makePool(0x15655e0,"TextureLoading");
    makeHeap(0x15656b0,"Event Queue Script");
    makeHeap(0x15657b0,"Event Queue Bucket");
    makeHeap(0x15658b0,"Vox Requests");
    memset(g_15659c0,0,10);
    g_15659ca=g_15659cb=g_15659cc=g_15659cd=false;
}
#include "unk/audio-725.h"   // the audio memory block globals g_16221e0.. (arm.cpp)
extern void* g_15659b0;
static void safe2(U32 a) { MakeThreadSafe((Unk_c7e4c0_this*)alloc2(a)); }

// @func 0x00008420
void sub_0008420(int,char**) {
    static const struct { U32 id,addr; } bindings[]={
        {5,0x1559970},{6,0x1559a70},{7,0x1559b70},{8,0x1559c70},{9,0x1559d40},
        {11,0x1562580},{12,0x1562a00},{13,0x1564080},{17,0x1564180},{15,0x1564280},
        {20,0},{21,0},{23,0x1564a50},{29,0x1564b50},{31,0x1564c20},{32,0x1564cf0},
        {33,0x1564df0},{34,0x1564ef0},{39,0x15650f0},{38,0},{46,0x1565290},
        {47,0x1565360},{48,0x15655e0},{66,0x1565510},{49,0x1563300},{50,0x1563780},
        {53,0x1564ff0},{51,0x1563c00},{52,0x1562e80},{63,0x15656b0},{64,0x15657b0},{65,0x15658b0}
    };
    for(auto& b:bindings) reg2(b.id,b.addr?alloc2(b.addr):nullptr);
    auto slots=(Slot2*)g_1556320;
    for(int i=0;i<24;i++) reg2(slots[i].context,slots[i].allocator());
    sub_00092a0();
    auto size=sub_0c7d010;
    auto mapped=[](U32 id){return (U8*)sub_0c7cf50(id,"",0,"");};
    auto audio=[&](void*& ptr,U32& blockSize,U32& blockAlign,U32 id) {
        blockSize=size(id);
        blockAlign=sub_0c7d050(id);
        ptr=mapped(id);
    };
    audio(g_16221e0,g_16221e8,g_16221ec,101);
    audio(g_16221f8,g_1622200,g_1622204,102);
    auto cpu=(Unk_TaggedHeap*)alloc2(0x1559e80);
    auto gpu=(Unk_TaggedHeap*)alloc2(0x155e200);
    auto init=[](Unk_TaggedHeap* h,U32 id,U64 bytes) {
        auto p=lookup2(id)->vf_48(bytes,0x200000,"",0,"");
        sub_0c66360(h,0x100000,(U8*)p,bytes,0);
    };
    init(cpu,5,size(22)+size(24)+size(25)+size(127)+size(129)+size(130));
    sub_0c7d1f0(cpu);
    init(gpu,6,size(23)+size(131));
    ((U8*)gpu)[0x4358]=0;
    sub_0c7d200(gpu);
    g_15659b0=mapped(118);
    RECON_ASSERT(g_15659b0,"s_networkMemoryAddr != 0",ALLOCATOR_FILE,"Init",0x1cb);
    sub_0009350(g_15659b0,size(118));
    pool2(0x1559d40)->Pool2::vf_e0(mapped(21),size(21));
    auto tag=[](U32 address,Unk_TaggedHeap* h,U64 bytes,U64 tag,U64 n,const char* name) {
        initTag2(alloc2(address),h,bytes,tag,n);
        alloc2(address)->field_48=name;
    };
    tag(0x1562580,cpu,size(24),0x574b7a9b,1,"Single Game Frame");
    tag(0x1562a00,cpu,size(25)/2,0x84c36771,2,"Double Game Frame");
    for(int i=0;i<2;i++) {
        auto p=mapped(26+i);
        auto n=size(26+i)/2;
        ((AllocatorHeap*)alloc2(0x15656b0+256*i))->sub_0c7ece0(p,p+n,n,3);
    }
    ((AllocatorHeap*)alloc2(0x15658b0))->sub_0c7ec80(mapped(28),size(28),1);
    Unk_AllocContext c;
    for(int i=0;i<24;i++) {
        auto& s=slots[i];
        auto a=s.allocator();
        if(!a) continue;
        a->field_48=s.name;
        sub_0c7d090(&c,s.map);
        if(c.field_00==8) continue;
        auto n=size(s.map);
        if(!n) continue;
        auto p=sub_0c7cf50(s.map,s.file,s.line,"static void IAllocator::Init(int, char **)");
        if(s.kind==0) sub_0c7ec20((Unk_Allocator*)s.heap,p,n);
        else if(s.kind==1) ((Pool2*)s.pool)->Pool2::vf_e0(p,n);
        else RECON_ASSERTF(false,"false",ALLOCATOR_FILE,"Init",0x20c,"Unknown Allocator Setup Type '%d'",s.kind);
    }
    auto bind=[&](U32 addr,U32 id,U32 ctx,U32 align) {
        Unk_AllocContext context={ctx};
        auto mem=sub_0c812c0(size(id),&context,align);
        pool2(addr)->Pool2::vf_e0(mem,size(id));
    };
    bind(0x15650f0,66,5,16);
    alloc2(0x15650f0)->sub_0c7e5f0(false);
    bind(0x1565290,125,5,128);
    safe2(0x1565290);
    c.field_00=5;
    PushAllocator(&c,"",0,"");
    auto mem=sub_0c812c0(size(126),&c,128);
    sub_0009390((DeferredPool2*)alloc2(0x1565360),mem,size(126));
    safe2(0x1565360);
    PopAllocator();
    sub_0c7d090(&c,128);
    mem=sub_0c812c0(size(128),&c,65536);
    sub_0c7ec20((Unk_Allocator*)alloc2(0x1564ff0),mem,size(128));
    safe2(0x1564ff0);
    bind(0x15655e0,139,7,128);
    safe2(0x15655e0);
    bind(0x1565510,143,5,128);
    tag(0x1563300,cpu,size(129),0x6476b47f,4,"Game To GPU");
    tag(0x1563780,cpu,size(130),0x84c36771ull+0x6730fc03,2,"Render To GPU");
    tag(0x1563c00,gpu,size(131),0x84c36771ull+0x42aca1c,2,"Render Resource To GPU");
    tag(0x1562e80,cpu,size(127),0x84c36771ull+0x522d787e,1,"Single Render Frame");
    sub_00094c0();
    sub_0009550();
    auto timing=(U8*)g_1524a70.field_18;
    bool keep=timing && *(float*)(timing+0x60)==0;
    for(unsigned i=0;i<67;i++) if(auto a=lookup2(i)) a->vf_38(keep,0);
    const U32 shared[]={0x1559970,0x1559a70,0x1559b70,0x1559c70,0x1559d40,0x1562580,0x1562a00,0x1564a50,0x1564080,0x1564280};
    for(auto addr:shared) safe2(addr);
    sub_00095a0();
    for(unsigned i=0;i<67;i++) {
        c.field_00=i;
        sub_0986950((Unk_AllocContextRange*)(g_1556320+0x3000+24*i),&c);
    }
}
