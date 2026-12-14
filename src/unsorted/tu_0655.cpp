// Reconstruction of TU 655 (5 functions).
// No source-path string is attributed to this TU.
//
// Status: reconstructed.

#include "unk/startup.h"

// @func 0x00671be0
// Called once by SystemInit.  Hands three static buffers to sub_0c844c0
// (msg.cpp), binds an object to each of the 27 message channels (0..0x1a) with
// sub_0c84490 (msg.cpp), then passes the same buffer block to sub_0bedad0.
// Original name UNRESOLVED.
void sub_0671be0(void)
{
    Unk_671be0_bufs bufs;            // [rbp-0x40]
    bufs.field_00 = g_1601b90;
    bufs.field_08 = 0x1800;
    bufs.field_10 = g_1603390;
    bufs.field_18 = 0x1800;
    bufs.field_20 = g_1604b90;
    bufs.field_28 = 0x4000;
    sub_0c844c0(&bufs);

    sub_0c84490(0x00, &g_153d948);
    sub_0c84490(0x01, &g_16018e0);
    sub_0c84490(0x02, &g_153d948);
    sub_0c84490(0x03, &g_153d948);
    sub_0c84490(0x04, &g_153d948);
    sub_0c84490(0x05, &g_153d948);
    sub_0c84490(0x06, &g_1601900);
    sub_0c84490(0x07, &g_1601920);
    sub_0c84490(0x08, &g_1601940);
    sub_0c84490(0x09, &g_1601960);
    sub_0c84490(0x0a, &g_1601980);
    sub_0c84490(0x0b, &g_16019a0);
    sub_0c84490(0x0c, &g_16019c0);
    sub_0c84490(0x0d, &g_16019e0);
    sub_0c84490(0x0e, &g_1601a00);
    sub_0c84490(0x0f, &g_1601a20);
    sub_0c84490(0x10, &g_1601a40);
    sub_0c84490(0x11, &g_1601a60);
    sub_0c84490(0x12, &g_1601a80);
    sub_0c84490(0x13, &g_1601aa0);
    sub_0c84490(0x14, &g_1601ac0);
    sub_0c84490(0x15, &g_1601ae0);
    sub_0c84490(0x16, &g_1601b00);
    sub_0c84490(0x17, &g_1601b20);
    sub_0c84490(0x18, &g_1601b40);
    sub_0c84490(0x19, &g_1601b60);
    sub_0c84490(0x1a, &g_1601b80);

    sub_0bedad0(&bufs);
}

// @func 0x00671e00
// Empty function (single 'ret').  SystemInit calls it when 'noredis' is not on
// the command line and g_153d930.field_15 is 0.  Original name UNRESOLVED.
void sub_0671e00(void)
{
}

#include "../shared/corelib/memory/allocator-pool.h"
void sub_0c84580(uint32_t,bool);
void sub_0bedbe0(bool);
void sub_0bedcf0(uint32_t,bool);
struct Unk_DoutJob;
void sub_0bef6a0(Unk_DoutJob*);
extern Unk_AllocatorPool_14f47b0 g_1608b90;
extern "C" int __cxa_atexit(void(*)(void*),void*,void*);
extern char g_1520448[];
inline void* operator new(size_t,void* p) noexcept {return p;}
// Private class in TU 1387. Call its constructor on the channel storage.
void initTty(Unk_MsgChannelObj*,int,const char*) asm("_ZN18Unk_MsgTty_14f2800C2EiPKc");
void destroyPool(void*) asm("_ZN25Unk_AllocatorPool_14f47b0D2Ev");

// @func 0x00671e10
void sub_0671e10() {}

// @func 0x00671e20
void sub_0671e20(const uint8_t* config)
{
    sub_0c84580(1,false);
    for (unsigned i=3;i<=5;++i) sub_0c84580(i,true);
    for (unsigned i=7;i<=25;++i)
        if (i!=21) sub_0c84580(i,false);
    sub_0bedbe0(!config[0x2e85]);
    for (unsigned i=3;i<=5;++i) sub_0bedcf0(i,true);
}

// @func 0x00671f80
void sub_0671f80()
{
    initTty(&g_16018e0,0,"stdout");
    initTty(&g_1601900,1,"error");
    initTty(&g_1601920,3,"audio");
    initTty(&g_1601940,4,"process");
    initTty(&g_1601960,5,"camera");
    initTty(&g_1601980,6,"animation");
    initTty(&g_16019a0,7,"ai");
    initTty(&g_16019c0,8,"particles");
    initTty(&g_16019e0,8,"io");
    initTty(&g_1601a00,8,"level");
    initTty(&g_1601a20,9,"player");
    initTty(&g_1601a40,10,"physics");
    initTty(&g_1601a60,11,"script");
    initTty(&g_1601a80,12,"shader");
    initTty(&g_1601aa0,13,"hud");
    initTty(&g_1601ac0,14,"net");
    initTty(&g_1601ae0,14,"net2");
    initTty(&g_1601b00,15,"havok");
    initTty(&g_1601b20,15,"dialogue");
    initTty(&g_1601b40,15,"melee");
    initTty(&g_1601b60,15,"cutscene");
    sub_0bef6a0((Unk_DoutJob*)&g_1601b80);
    new(&g_1608b90) Unk_AllocatorPool_14f47b0(nullptr);
    __cxa_atexit(destroyPool,&g_1608b90,g_1520448);
}
