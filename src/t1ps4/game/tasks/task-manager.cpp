// t1ps4/src/game/tasks/task-manager.cpp
// TU 631, 0x064fc70..0x06573ae, 81 pending functions. Reconstructed by pending9.
// INFERRED field roles, external prototypes and class layouts unless noted.
#include "unk/task-checkpoint.h"

// Checkpoint snapshots. Offsets and widths follow each save/restore pair.
static const char file631[]="c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/tasks/task-manager.cpp";
volatile I64 g_1600bd0;
static float g_1600b78;
void* g_1600e10;


// @func 0x0064fc70
float sub_064fc70() { return g_1600b78; }

// @func 0x0064fc80
Unk_GameTaskMgrLock::Unk_GameTaskMgrLock() : m_pLock(&g_1600bd0) {
    volatile I64* lock=&g_1600bd0;   // Q14: the spin reads the global, not the member
    for (U64 n=1;*lock || !__sync_bool_compare_and_swap(lock,0,-1);++n) {
        if (n>10000) sub_0c823f0(1);
        __builtin_ia32_pause();
    }
    __builtin_ia32_lfence();
}

// @func 0x0064fcf0 sym=_ZN19Unk_GameTaskMgrLockD2Ev
Unk_GameTaskMgrLock::~Unk_GameTaskMgrLock() {
    volatile I64* lock = m_pLock;
    __builtin_ia32_sfence();
    __sync_lock_test_and_set(lock,I64(0));
}
struct Stats631 {
    struct Entry { U32 id; I32 value; } entries[1170];
    U16 count;
};

// @func 0x0064fd00
bool sub_064fd00(Stats631* stats) {
    U32 id=0;
    I32 value=0;
    stats->count=sub_04f6c00(g_15eed78,false);
    for (U32 i=0;i<stats->count;++i) {
        sub_04f6e10(g_15eed78,false,i,&id,&value);
        stats->entries[i].id=id;
        stats->entries[i].value=value;
    }
    return true;
}

// @func 0x0064fda0
bool sub_064fda0(Stats631* stats,I32 reset) {
    if (reset==8) return true;
    ResetStats(g_15eed78,3,reset);
    for (int i=0;i<stats->count;++i) {
        auto e=stats->entries[i];
        U32 flags=sub_04f4940(g_15eed78,e.id);
        if (flags&0x40000) continue;
        bool apply=false;
        switch (reset) {
        case 1: apply=(flags&0x4060)==0x4000; break;
        case 3: case 4: apply=!(flags&8); break;
        case 5: apply=(flags&0x4010)==0x4000; break;
        case 2: case 6: case 7: case 8: {
            int index=reset==2?0:reset-5;
            const char* reason[]={"Full","Movie","Done","Skip"};
            RECON_ASSERTF(false,"false",file631,"RestoreCheckpoint",0xa7+3*index,
                          "We should not be restoring checkpoints on DC::kResetType%s",reason[index]);
            break;
        }
        }
        if (apply) sub_04f49d0(g_15eed78,e.value,e.id,true);
    }
    return true;
}
struct Tasks631 {
    struct Entry { U32 id,state,field_08,flags; I32 difficulty; } entries[640];
    U16 count;
};
static void collect631(GameTaskSubnodeCollection& list) {
    list.m_id=~0u;
    auto story=sub_0810ac0();
    sub_0837fb0(&list,(const U32*)&story,false);
}

// @func 0x0064ffa0
bool sub_064ffa0(Tasks631* out) {
    GameTaskSubnodeCollection collection;
    collection.m_id=~0u;
    auto story=sub_0810ac0();
    sub_0837fb0(&collection,(const U32*)&story,false);
    out->count=collection.m_numTaskSubnodes;
    for (U32 i=0;i<collection.m_numTaskSubnodes;++i) {
        auto t=collection.m_subnodes[i];
        auto& e=out->entries[i];
        e.id=t->m_id;
        e.state=t->m_state;
        e.difficulty=t->field_6a;
        e.flags=t->field_64;
        if (sub_031e110(t) && e.state==3) e.difficulty=at<I32>(g_156a488,0x2f30);
    }
    return true;
}

// @func 0x00650080
bool sub_0650080(Tasks631* saved,I32 restoreState) {
    GameTaskSubnodeCollection collection;
    collect631(collection);
    for (int i=0;i<saved->count;++i) {
        auto& e=saved->entries[i];
        if (auto t=sub_08380a0(&collection,e.id)) {
            if (restoreState) {
                t->m_state=e.state;
                t->field_64=e.flags;
            }
            t->field_6a=e.difficulty;
        }
    }
    return true;
}
struct Clocks631 {
    struct Entry {
        I32 index,value;
        I64 frame,stamp;
        U32 field_24,field_18,field_28;
        I64 field_2c,field_30;
    } clocks[10];
    U16 count;
};
static_assert(offsetof(Clocks631,count)==0x230,"clock snapshot");

// @func 0x00650180
bool sub_0650180(Clocks631* out) {
    out->count=((Unk_NdFrameState*)g_156a480)->sub_09b3ec0();
    for (U32 i=0;i<U32(((Unk_NdFrameState*)g_156a480)->sub_09b3ec0());++i) {
        const I32 index=((Unk_NdFrameState*)g_156a480)->sub_09b3ed0(i);
        auto& e=out->clocks[i];
        auto clock=(U8*)g_156a480+0x48+0x48*ptrdiff_t(index);
        e.index=index;
        e.value=at<I32>(clock,0);
        e.frame=at<I32>(clock,16);
        e.stamp=at<I32>(clock,20);
        e.field_24=at<U32>(clock,36);
        e.field_18=at<U32>(clock,24);
        e.field_28=at<U32>(clock,40);
        e.field_2c=at<I32>(clock,44);
        e.field_30=at<I32>(clock,48);
    }
    return true;
}
struct Times631 { I32 game,photo; };

// @func 0x00653f60
void sub_0653f60(Times631* out) {
    // The original clears the record (one qword store) before filling it.
    out->game=0;
    out->photo=0;
    out->game=at<I32>(g_156a480,0xa0);
    out->photo=at<I32>(g_156a480,0x1c0);
}

// @func 0x00653f90
void sub_0653f90(Times631* before) {
    // Q14: each delta is passed by address from its own 8-byte slot.
    union { I32 value; U64 raw; } frames;
    union { U32 value; U64 raw; } change;
    union { I32 value; U64 raw; } photo;
    I32 game=at<I32>(g_156a480,0xa0);
    I32 photoNow=at<I32>(g_156a480,0x1c0);
    I32 diff=game-before->game;
    if (diff) {
        frames.value=diff;
        change.value=diff;
        sub_0895b80(&g_167b580,&change.value);
        sub_070d450(&g_1622210,diff);
        vf<void>(g_1566198,0x28,diff);
        sub_0021ce0(diff);
        sub_0bcd1a0(&frames.value);
    }
    I32 other=photoNow-before->photo;
    if (other) {
        photo.value=other;
        sub_02f40c0(g_158bf10,&photo.value);
    }
}

// @func 0x00650240
bool sub_0650240(Clocks631* in) {
    Times631 old;
    sub_0653f60(&old);
    for (int i=0;i<in->count;++i) {
        auto& e=in->clocks[i];
        auto clock=(U8*)g_156a480+0x48+0x48*e.index;
        at<I32>(clock,0)=e.value;
        at<I32>(clock,16)=e.frame;
        at<I32>(clock,20)=e.stamp;
        at<U32>(clock,24)=e.field_18;
        at<U32>(clock,36)=e.field_24;
        at<U32>(clock,40)=e.field_28;
        at<I32>(clock,44)=e.field_2c;
        at<I32>(clock,48)=e.field_30;
    }
    sub_0653f90(&old);
    return true;
}

// @func 0x00650350
void sub_0650350(void* data) {
    auto p=(U8*)data;
    at<I32>(p,0)=100;
    memset(p+8,0,0x458);
    memset(p+0x460,0xff,32);
    memset(p+0x540,0,32);
    at<U32>(p,0x480)=0;
    sub_0403a30(p+0x484);
    p[0x4c0]=0;
}
static void copyInventory631(U8* p,const U8* initial) {
    // The assignment skips the alignment gaps in the saved record.
    memcpy(p,initial,4);
    memcpy(p+8,initial+8,0x364);
    memcpy(p+0x370,initial+0x370,0x128);
    memcpy(p+0x4a0,initial+0x4a0,0x28);
    memcpy(p+0x4d0,initial+0x4d0,0x6c);
    memcpy(p+0x540,initial+0x540,0x20);
}
struct Table631 { I32 count; U8* entries; };

// @func 0x006503d0
void sub_06503d0(void* data) {
    alignas(16) U8 initial[0x560]={};
    sub_0650350(initial);
    copyInventory631((U8*)data,initial);
}

// @func 0x00650670
void sub_0650670(void* data) {
    auto words=(U64*)data;
    auto p=(U8*)data;
    at<I32>(p,0)=100;
    memset(p+0x3f0,0,0x70);
    at<U32>(p,0x480)=0;
    sub_0403a30(p+0x484);
    p[0x4c0]=0;
    for (int i=0;i<18;++i) p[0x34+48*i]=0;
    at<U64>(p,0x370)=0;
    auto table=(const Table631*)sub_0459fc0();
    for (int i=0;i<56;++i) {
        if (i<table->count) {
            U32 id=at<U32>(table->entries,88*i);
            if (id==0xdcfb0bb2 || id==0xeb88bb5e) continue;
        }
        at<U16>(p,0x380+2*i)=0;
    }
    for (size_t i=0;i<sub_00691f0(g_156abe0);++i) {
        auto kind=at<I32>(sub_0069210(g_156abe0,i),44);
        if (kind!=2 && kind!=4) words[0x540/8+(i>>6)]&=~(1ull<<(i&63));
    }
}

// @func 0x00650810
void sub_0650810(void* p,I32 id) {
    auto src=(U8*)sub_06bedd0(id);
    if (!src) return;
    memcpy((U8*)p+8,src,0x378);
    auto table=(const Table631*)LookupPointer(0x1d2671be);
    struct Row { U32 id, rest[9]; };   // 40-byte table row
    for (U32 i=0;i<(U32)table->count;++i) {
        auto entry=sub_0bc4820(at<const Unk_DcMap*>(src,0x368),((const Row*)table->entries)[i].id);
        if (entry) ((U8*)p+0x460)[i]=*(I32*)entry-1;
    }
}

// @func 0x006508b0
void sub_06508b0(void* p,I32 id) {
    auto map=(const Unk_DcMap*)LookupPointer(g_15dee08[0x32]?0xe82824f:0x37d56839);
    if (!map) return;
    auto values=(const Unk_DcMap*)sub_0bc4820(map,id);
    if (!values) return;
    auto table=(const Table631*)sub_0459fc0();
    for (int i=0;i<table->count && i<56;++i) {
        auto v=(U16*)sub_0bc4820(values,at<U32>(table->entries,88*i));
        if (v) {
            auto& maximum=at<U16>(table->entries,88*i+28);
            ((U16*)p)[0x380/2+i]=*v<maximum?*v:maximum;
        }
    }
}

struct Id631 { U32 id; };
struct Entry631 { U32 id; U8 pad_04[0x2c]; };
struct Flags631 { U8 pad_000[0x480]; U32 bits; };

// @func 0x00650970
void sub_0650970(void* p,I32 id) {
    auto table=(const Table631*)sub_0459fe0();
    if (!table) return;
    auto map=(const Unk_DcMap*)LookupPointer(g_15dee08[0x32]?0xa4ca6351:0xc1fbab61);
    if (!map) return;
    auto values=(const Table631*)sub_0bc4820(map,id);
    if (!values) return;
    auto flags=(Flags631*)p;
    for (size_t i=0;i<U32(values->count);++i)
        for (size_t j=0;j<U32(table->count);++j)
            if (((const Id631*)values->entries)[i].id==((const Entry631*)table->entries)[j].id)
                flags->bits|=1u<<(j&31);
}
static void preset631(void* p,U32 inventory,U32 values,U32 flags) {
    sub_0650810(p,inventory);
    sub_06508b0(p,values);
    sub_0650970(p,flags);
    at<U8>(p,0x4c0)=0;
    at<U32>(p,0x4c4)=0;
}

// @func 0x00650a30
void sub_0650a30(void* p,void* src) { preset631(p,at<U32>(src,32),at<U32>(src,40),at<U32>(src,52)); }

// @func 0x00650ba0
void sub_0650ba0(void* p,void* src) { preset631(p,at<U32>(src,36),at<U32>(src,44),at<U32>(src,56)); }

// @func 0x00650d10
void sub_0650d10(void* p,void* src) { preset631(p,at<U32>(src,32),at<U32>(src,48),at<U32>(src,52)); }

// @func 0x00650e80
void sub_0650e80(void* tasks) {
    auto p=(U8*)tasks+0x80;
    auto end=(U8*)tasks+0x13840;
    for (;p!=end;p+=0x560) sub_0650350(p);
}

// @func 0x00650f20
void sub_0650f20(void* tasks) { at<U32>(tasks,0x13840)=0; }

// @func 0x00650f30
void sub_0650f30(void* data) {
    auto p=(U8*)data;
    sub_0650350(p);
    sub_0650350(p+0x560);
    // Construct all 32 records before the original bulk clear.
    for (int i=0xac0;i<0x58c0;i+=0x270) {
        auto rec=p+i;
        at<U64>(rec,0)=0;
        at<I32>(rec,8)=-1;
        rec[12]=sub_0062b40();
        at<I32>(rec,16)=0;
        at<Unk_Vec4>(rec,32).m=_mm_setzero_ps();
        at<Unk_Vec4>(rec,48).m=_mm_set_ps(1,0,0,0);
        at<U64>(rec,64)=0;
        zone631(rec+0x50);
        at<U64>(rec,0xe8)=0;
        at<U32>(rec,0xf0)=0;
        frame631(rec+0x100);
        at<U64>(rec,0x160)=0;
        at<U32>(rec,0x168)=0;
        for (int j=0x1a0;j<=0x260;j+=64) rec[j]&=~1;
    }
    memset(p+0xac0,0,0x4e14);
}

// @func 0x00651100
void sub_0651100(void* p) {
    sub_06503d0(p);
    sub_06503d0((U8*)p+0x560);
    at<U32>(p,0x58c0)=at<U32>(p,0x58d0)=0;
}

// @func 0x00651140
void sub_0651140(void* p) {
    sub_0650670(p);
    preset631((U8*)p+0x560,0xdf9339e3,0xa8870a8b,0x80a472cb);
    at<U32>(p,0x58c0)=at<U32>(p,0x58d0)=0;
}

// @func 0x006512e0
void sub_06512e0() {}

static U8* g_1600b80;
static Unk_SerialSaveData* g_1600b88;
static U8* g_1600b90;
static Clocks631* g_1600b98;
static Tasks631* g_1600ba0;
static Stats631* g_1600ba8;
static U8* g_1600bb0;
static U8* g_1600bb8;
static bool g_1600bc0;
U8 g_1600bf2;
I32 g_15203a0=-1;
static_assert(sizeof(Stats631)==0x2494 && sizeof(Tasks631)==0x3204 && sizeof(Clocks631)==0x238,"snapshot strides");
static bool allocated631() {
    return g_1600b80 && g_1600b88 && g_1600b90 && g_1600b98 && g_1600ba0 && g_1600ba8;
}
static void initBodies631(U8* bodies) {
    for (U32 j=0;j<10;++j) {
        auto body=bodies+0x450*j;
        at<Unk_Vec4>(body,0).m=_mm_set_ps(1,0,0,0);
        at<Unk_Vec4>(body,16).m=_mm_setzero_ps();
        body[0x420]=body[0x421]=0;
        memset(body+0x424,0,16);
        body[0x434]=sub_0062a30();
        body[0x435]=0;
        at<float>(body,28)=1;
        for (int i=0;i<32;++i) {
            at<Unk_Vec4>(body,32+32*i).m=_mm_setzero_ps();
            at<Unk_Vec4>(body,48+32*i).m=_mm_set_ps(1,0,0,0);
        }
    }
}

// @func 0x006512f0
void sub_06512f0() {
    AllocatorHeap heap;
    U32 bytes=sub_0c7d010(0x5c);
    heap.sub_0c7ec20(sub_0c814f0(bytes,0x5c),bytes);
    PushAllocator((Unk_Allocator*)&heap,"",0,"");
    RECON_ASSERT(!g_1600b80 && !g_1600b88 && !g_1600b90 && !g_1600b98 && !g_1600ba0 &&
                 !g_1600ba8 && !g_1600bb0 && !g_1600bb8,"!s_checkpoint && !s_checkpointedSerialSaveData && "
                 "!s_checkpointedBodyManagerState && !s_checkpointedGameClocks && !s_checkpointedTasks && "
                 "!s_checkpointedStats && !s_chapterCheckpoint && !s_playerKilledCheckpoint",file631,"StaticInit",0x223);
    auto check=new U8[0xb1c0];
    sub_0650f30(check);
    sub_0650f30(check+0x58e0);
    g_1600b80=check;
    g_1600b88=new Unk_SerialSaveData[2];
    auto bodies=new U8[0x5660];
    initBodies631(bodies);
    initBodies631(bodies+0x2b30);
    g_1600b90=bodies;
    g_1600b98=new Clocks631[2];
    g_1600ba0=new Tasks631[2];
    g_1600ba8=new Stats631[2];
    g_1600bb0=(U8*)operator new(0x13850);
    sub_0650e80(g_1600bb0);
    g_1600bb8=(U8*)operator new(0x560);
    sub_0650350(g_1600bb8);
    RECON_ASSERT(allocated631() && g_1600bb0 && g_1600bb8,
                 "s_checkpoint && s_checkpointedSerialSaveData && s_checkpointedBodyManagerState && s_checkpointedGameClocks && "
                 "s_checkpointedTasks && s_checkpointedStats && s_chapterCheckpoint && s_playerKilledCheckpoint",file631,"StaticInit",0x233);
    PopAllocator();
}

// @func 0x006517a0
void sub_06517a0() {
    Unk_GameTaskMgrLock lock;
    sub_04f9930();
    sub_06d06f0(&g_16107e8);
    sub_00d8a60(&g_1575558);
    if (g_1600b80 && g_1600b88 && g_1600b90) {
        for (int i=0;i<2;++i) {
            sub_0651100(g_1600b80+0x58e0*i);
            sub_06d06f0(g_1600b88+i);
            at<I32>(g_1600b90,0x2b20+0x2b30*i)=0;
            g_1600b98[i].count=0;
            g_1600ba0[i].count=0;
            g_1600ba8[i].count=0;
        }
        sub_06503d0(g_1600bb8);
        g_15203a0=-1;
    }
}

// @func 0x00651970
void sub_0651970(bool value) { g_1600bc0=value; }
static U32 chapter631(U32 id) {
    U32 i=0;
    while (i<at<U32>(g_1600bb0,0x13840) && at<U32>(g_1600bb0,i*4)!=id) ++i;
    return i;
}

// @func 0x00651980
void sub_0651980(U32 id) {
    Unk_GameTaskMgrLock lock;
    RECON_ASSERT(g_1600bb0 && g_1600b80,"s_chapterCheckpoint && s_checkpoint",file631,"RememberChapter",0x2b8);
    U32 i=chapter631(id);
    if (i>28) return;
    auto& count=at<U32>(g_1600bb0,0x13840);
    if (i==count) {
        at<U32>(g_1600bb0,i*4)=id;
        ++count;
    }
    auto dst=g_1600bb0+0x80+0xac0*i;
    memcpy(dst,g_1600b80,0x560);
    memcpy(dst+0x560,g_1600b80+0x560,0x560);
}

// @func 0x00651ac0
void sub_0651ac0(void* tasks) {
    Unk_GameTaskMgrLock lock;
    memcpy(g_1600bb0,tasks,0x74);
    for (int i=0x80;i<0x13840;i+=0x560)
        copyInventory631(g_1600bb0+i,(U8*)tasks+i);
    at<U32>(g_1600bb0,0x13840)=at<U32>(tasks,0x13840);
}

// @func 0x006520b0
void sub_06520b0() {
    if (!g_1600bf2) return;
    GameTaskSubnodeCollection tasks;
    tasks.m_id=~0u;
    auto story=sub_0810ac0();
    sub_0837fb0(&tasks,(const U32*)&story,true);
    bool prefix=true;
    for (size_t i=0;i<tasks.m_numTaskSubnodes;++i) {
        auto t=tasks.m_subnodes[i];
        if (!t->m_pDefault) continue;
        if (sub_0837ad0(t))
            RECON_ASSERT(t->field_6a>=0,"pSub->m_instance.m_maxCompletedDifficulty >= 0",file631,"ValidateTaskGraph",0x2e4);
        const I16 difficulty=t->field_6a;
        if (difficulty<0) prefix=false;
        if (difficulty>=0) RECON_ASSERT(prefix,"false",file631,"ValidateTaskGraph",0x2ec);
    }
}

// @func 0x00652200
void sub_0652200(U32 id) {
    // The original checks the capacity only, even when no id matched.
    auto i=chapter631(id);
    if (i>28) return;
    auto src=g_1600bb0+0x80+0xac0*i;
    for (int j=0;j<2;++j) {
        auto out=g_1600b80+j*0x58e0;
        memcpy(out,src,0x560);
        memcpy(out+0x560,src+0x560,0x560);
    }
}
static void snapshot631(Process* player,void* data) {
    Unk_BoxedValue out,zero={},arg={0,0,9};
    sub_0becb40((void**)&arg.m_value,data);
    sub_0a71ca0(&out,nullptr,0,0x32dd7fc4,player->m_pHandle,player->field_8c,&arg,&zero,&zero,&zero);
}

// @func 0x006522c0
void sub_06522c0() {
    Unk_GameTaskMgrLock lock;
    if (auto player=(Process*)GetPlayer(0)) {
        g_15203a0=sub_04ab7a0(vf<U32>(player,0x260));
        snapshot631(player,g_1600bb8);
    }
}
static const char check631[]="s_checkpoint && s_checkpointedSerialSaveData && s_checkpointedBodyManagerState && s_checkpointedGameClocks && s_checkpointedTasks && s_checkpointedStats";

// @func 0x00653570
void sub_0653570(U32 index,void* check,Unk_SerialSaveData* serial,void* body,void* clock,void* task,void* stat) {
    RECON_ASSERT(check && serial && body && clock && task && stat,"pCheck && pSerial && pBody && pClock && pTask && pStat",
                 file631,"SetCheckpointFromSaveDataNoLock",0x3c6);
    RECON_ASSERT(allocated631(),check631,file631,"SetCheckpointFromSaveDataNoLock",0x3cc);
    memcpy(g_1600b80+(U64)index*0x58e0,check,0x58e0);
    sub_06d0710(g_1600b88+index,serial);
    memcpy(g_1600b90+(U64)index*0x2b30,body,0x2b30);
    memcpy(g_1600b98+index,clock,0x238);
    memcpy(g_1600ba0+index,task,0x3204);
    memcpy(g_1600ba8+index,stat,0x2494);
}

// @func 0x00653740
void sub_0653740(void** check,void** serial,void** body,void** clock,void** task,void** stat,void** chapter) {
    RECON_ASSERT(check && serial && body && clock && task && stat && chapter,
                 "ppCheck && ppSerial && ppBody && ppClock && ppTask && ppStat && ppChapterCheck",
                 file631,"GetCheckpointForSaveData",0x3a7);
    *check=g_1600b80;
    *serial=g_1600b88;
    *body=g_1600b90;
    *clock=g_1600b98;
    *task=g_1600ba0;
    *stat=g_1600ba8;
    *chapter=g_1600bb0;
}

// @func 0x00653820
void sub_0653820(U32 index,void* check,Unk_SerialSaveData* serial,void* body,void* clock,void* task,void* stat) {
    Unk_GameTaskMgrLock lock;
    sub_0653570(index,check,serial,body,clock,task,stat);
}

// @func 0x006538d0
void sub_06538d0(U32 index,void* check) {
    Unk_GameTaskMgrLock lock;
    RECON_ASSERT(check,"pCheck",file631,"SetCheckpointFromSaveDataForNewGamePlus",0x3da);
    RECON_ASSERT(g_1600b80,"s_checkpoint",file631,"SetCheckpointFromSaveDataForNewGamePlus",0x3db);
    auto p=g_1600b80+0x58e0*(U64)index;
    memcpy(p,check,0x58e0);
    sub_0651140(p);
    if (!index) {
        copyInventory631(g_1600bb8,p);
        g_15203a0=-1;
    }
}

// @func 0x00653c40
void sub_0653c40(void* chapter) {
    Unk_GameTaskMgrLock lock;
    // The original passes the address of the pointer, not its value (lea at 0x653c99).
    memcpy(&g_1600bb0,chapter,0x13850);
}

// @func 0x00653d40
bool sub_0653d40(void* a,U32 b,void* context) {
    auto counters=(U32*)context;
    auto task=sub_0833650(a,b);
    if (task) {
        if ((task->m_flags88&16) && at<U32>(task,16)) ++counters[1];
        if (task->m_kind==counters[0]) return false;
    }
    return true;
}

// @func 0x00653cd0
U32 sub_0653cd0(U32 id,const Unk_SaveStoryId& story) {
    auto graph=sub_0834f10(g_164a780);
    if (story.m_value==g_1647ac4.m_value) graph=sub_0834ea0(g_164a780,0xd45f3154);
    U32 context[]={id,0};
    sub_0832f40(graph,sub_0653d40,context,false);
    return context[1];
}

// @func 0x00653d80
U32 sub_0653d80(U32 index) {
    Unk_GameTaskMgrLock lock;
    return *(U32*)(g_1600b80+(U64)index*0x58e0+0x58d0);   // index scaled in 64 bits (imul rax)
}

// @func 0x00653e10
bool sub_0653e10(Locator* out,U32 id) {
    Unk_GameTaskMgrLock lock;
    RECON_ASSERT(out,"pLoc",file631,"GetBuddyLocatorFromCheckpoint",0x414);
    auto p=g_1600b80;
    if (!at<U32>(p,0x4c4)) p+=0x560;
    if (!p[0x4c0]) return false;
    for (U32 i=0;i<at<U32>(p,0x4c4);++i) {
        if (at<U32>(p,0x530+4*i)==id) {
            *out=at<Locator>(p,0x4d0+32*i);
            return true;
        }
    }
    return false;
}

// @func 0x00653f30
bool sub_0653f30(void*,I32 kind) {
    if (kind!=4) return false;
    sub_06d1db0(g_1600b88,1,"Checkpoint");
    return true;
}

static Unk_TaskNode* task631(Process* p) { return at<Unk_TaskNode*>(p,0xc8); }
static Unk_TypeRecord g_1600d80;
static Unk_StateRecord g_1600e20,g_1600e40,g_1600e60;
U32 g_1600b70,g_1600b74;
U64 g_1600be0;
struct Slot631 { U32 name; Unk_ProcessHandle handle; };
Slot631 g_1600c00[16];
static_assert(sizeof(Slot631)==24,"continue character");

// @func 0x00654030
void* sub_0654030(void*,void* storage) {
    if (!storage) storage=operator new(0x100);
    sub_0a7d550(storage);
    at<U32>(storage,0xdc)=0;
    at<void**>(storage,0)=vt_14c98e8+2;
    at<U32>(storage,0xec)=0;
    return storage;
}

// @func 0x00654080
I32 sub_0654080(Process* p,void* info) {
    I32 result=sub_0838190(p,info);
    if (result>0) return result;
    at<float>(p,0xf4)=3.402823466e38f;
    at<U16>(p,0xf0)=0;
    at<U8>(p,0xf2)=0;
    return 0;
}
static bool valid631(Unk_ProcessHandle h) {
    return h.m_pRec && h.m_id && at<Process*>(h.m_pRec,8) && at<Process*>(h.m_pRec,8)->field_8c==h.m_id;
}

// @func 0x00654b10
Slot631* sub_0654b10(U32 name,bool create) {
    if (!name) return nullptr;
    I32 freeIndex=-1;
    for (int i=0;i<16;++i) {
        if (g_1600c00[i].name==name) return &g_1600c00[i];
        if (!g_1600c00[i].name && freeIndex<0) freeIndex=i;
    }
    if (!create || freeIndex<0) return nullptr;
    const char* fn="FindContinueCharacterSlot";
    RECON_ASSERT(freeIndex<16,"iFree < ARRAY_ELEMENT_COUNT(g_aContinueCharacterSlot)",file631,fn,0x586);
    Slot631* slot=g_1600c00+freeIndex;
    RECON_ASSERT(!slot->name,"g_aContinueCharacterSlot[iFree].m_spawnableName == INVALID_STRING_ID",file631,fn,0x587);
    RECON_ASSERT(!valid631(slot->handle),"g_aContinueCharacterSlot[iFree].m_hObject.HandleValid() == false",file631,fn,0x588);
    slot->name=name;
    return slot;
}

// The joypad array of g_156a480: 0x310-byte elements from +0x830 (0xe50 and 0x1160 here).
struct Pads631 { U8 pad[0x830]; struct Pad { U8 bytes[0x310]; } pads[5]; };

// @func 0x00655d50
void sub_0655d50(Process* p) {
    auto link=sub_08360e0(task631(p));
    if (!valid631(sub_04aac00(0))) {
        if (link->field_00) sub_0a7ddc0(p);
        vf<void>(p,0x200,link);
    }
    if (g_1526220<=.05f) {
        sub_0a44aa0((Unk_Joypad*)&((const Pads631*)g_156a480)->pads[2],true,1);
        sub_0a44aa0((Unk_Joypad*)&((const Pads631*)g_156a480)->pads[3],true,1);
    }
    sub_0838600(p);
}

// @func 0x00655e00
void sub_0655e00(Process* p) {
    sub_08388c0(p);
    I32 ms=I32(I64(sub_0a74fe0()*1000.0));
    if (sub_08360e0(task631(p))) {
        if (ms) {
            sub_04f4bd0(g_15eed78,ms,0xc15fff75,0);
            at<I32>(g_156a488,0x3518)+=ms;
            at<I32>(g_15eed2c,0x18)+=ms;
            if (at<I32>(p->field_b0,0x10)>at<I32>(g_15198f8,0x1c)) {
                g_15198f8[13]=1;
                at<I32>(g_15198f8,0x1c)=0x70000000;
                if (sub_00727f0(g_15198f8)>=2) sub_0841560(g_15ffd10,0xadbf74a9);
                else sub_0841560(g_15ffd10,0xce733862);
            }
        }
        switch (sub_0649970()) {
        case 3:
            sub_0072dd0(g_15198f8,sub_0a74fe0());
            sub_0072db0(g_15198f8,sub_0a74fe0());
            break;
        case 2: case 4: sub_0072db0(g_15198f8,sub_0a74fe0()); break;
        }
    }
    at<I32>(g_15eed2c,0x20)+=ms;
    vf<void>(p,0x1f0);
}

// @func 0x00655f20
void sub_0655f20() {
    if (g_1565b20 || !g_1a92110.sub_0c0a7b0()) return;
    auto task=sub_0834db0(g_164a780,0xf26a97ed,0xd006e7b5);
    if (!task || sub_0837a50(task)) return;
    sub_0836c10(task);
    g_1565b20=1;
    sub_031be40(g_158d680+16,nullptr,true,0,~0u,0,0,0,1);
    sub_031bfc0(g_158d680+16);
}

// @func 0x00655fd0
void sub_0655fd0(Process* p) {
    sub_08389e0(p);
    sub_0649ac0();
    float duration=vf<float>(p,0x1d0);
    if (duration>0 && sub_04ad080(0)) {
        bool a=false,b=false,c=false;
        if (GetPlayer(0)) {
            a=at<U8>(GetPlayer(0),0x13a4);
            b=at<U8>(GetPlayer(0),0x13a5);
            c=at<U8>(GetPlayer(0),0x13a6);
        }
        duration=(b?1.f:0.f)+(a&&c?3.25f:2.f);
    }
    at<float>(p,0xf4)=duration;
    g_1600b78=duration;
}

// @func 0x00656180
bool sub_0656180(Unk_TaskNode* t,void* mask) {
    if (!sub_08360e0(t)) return true;
    bool skip=at<U32>(sub_08360e0(t),0x3c)&0x10000;
    auto table=[t]() { return at<Table631*>(sub_08360e0(t),0x40); };
    if (table()) for (I32 i=0;i<table()->count;++i) {
        U32 name=at<U32>(table()->entries,i*8);
        if (skip && name==0x14fef648) continue;
        if (auto slot=sub_0654b10(name,false)) *(U32*)mask|=1u<<(slot-g_1600c00);
    }
    return true;
}
void sub_0652400(bool,U32,bool);

// @func 0x006560c0
void sub_06560c0(Process* p) {
    sub_08389f0(p);
    sub_0837650(task631(p),1);
    if (!sub_0837b10(task631(p))) {
        sub_0652400(false,0,false);
        if (!sub_0837af0(task631(p))) sub_0652400(true,0,false);
    }
    U32 used=0;
    sub_0836250(task631(p),sub_0656180,&used,false);
    for (int i=0;i<16;++i) if (!(used&(1u<<i))) {
        auto h=g_1600c00[i].handle;
        sub_0a7f5c0(h.m_pRec,h.m_id);
    }
}

// @func 0x006562b0
float sub_06562b0(Process* p) {
    float duration=at<float>(p,0xf4);
    return duration==3.402823466e38f?vf<float>(p,0x1d0):duration;
}
static Unk_ProcessStateObj* state631(const Unk_StateRecord* record,void** vt,size_t bytes) {
    auto state=(Unk_ProcessStateObj*)operator new(bytes);
    at<void**>(state,0)=vt+2;
    state->m_pRecord=record;
    return state;
}

// @func 0x006562d0
Unk_ProcessStateObj* sub_06562d0(const Unk_StateRecord* r,void*) { return state631(r,vt_14c9b00,32); }

// @func 0x00656300
void sub_0656300(Process* p) { sub_0a802a0(p,&g_1600e20); }

// @func 0x00656310
void sub_0656310(Unk_ProcessStateObj* s) {
    sub_0838cb0(s);
    at<I32>(s,24)=5;
}

// @func 0x00656a70
Unk_ProcessStateObj* sub_0656a70(const Unk_StateRecord* r,void*) { return state631(r,vt_14c9b48,32); }

// @func 0x00656aa0
void sub_0656aa0(Process* p) {
    if (sub_0a802a0(p,&g_1600e40) && GetPlayer(0)) at<U32>(GetPlayer(0),0x136c)=0;
}

// @func 0x00656d20
void sub_0656d20(Unk_ProcessStateObj* s) { sub_0839030(s); }

// @func 0x00656d30
Unk_ProcessStateObj* sub_0656d30(const Unk_StateRecord* r,void*) { return state631(r,vt_14c9b90,24); }

// @func 0x00656fe0
void sub_0656fe0(Process* p) { sub_08383b0(p); }

// @func 0x00656ff0
void sub_0656ff0(Process* p) { sub_08383b0(p); operator delete(p); }

// @func 0x00657010
void sub_0657010(Unk_ProcessStateObj* s) { sub_0a7d4a0(s); }

// @func 0x00657020
void sub_0657020(Unk_ProcessStateObj* s) { sub_0a7d4a0(s); operator delete(s); }

// @func 0x00657040
void sub_0657040(Unk_ProcessStateObj* s) { sub_0a7d4a0(s); }

// @func 0x00657050
void sub_0657050(Unk_ProcessStateObj* s) { sub_0a7d4a0(s); operator delete(s); }

// @func 0x00657070
void sub_0657070(Unk_ProcessStateObj* s) { sub_0a7d4a0(s); }

// @func 0x00657080
void sub_0657080(Unk_ProcessStateObj* s) { sub_0a7d4a0(s); operator delete(s); }

// @func 0x006570a0
void sub_06570a0() {
    g_1600b70=0;
    __atomic_exchange_n(&g_1600bd0,0,__ATOMIC_SEQ_CST);
    g_1600be0=0;
    g_1600b74=0x79e2f88d;
    for (auto& slot : g_1600c00) {
        slot.name=0;
        slot.handle.m_pRec=nullptr;
        slot.handle.m_id=0;
    }
    const char* name="TaskManager";
    auto id=StringToStringId(name,true);
    sub_0beb8e0(&g_1600d80,(void*)name,id,sub_0654030,0x10000,StringToStringId("NdTaskManager",true));
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1600d80,g_1520448);
    __atomic_exchange_n(&g_1600e10,nullptr,__ATOMIC_SEQ_CST);
    sub_001b9a0(&g_1600e20,name,"Active",sub_06562d0,StringToStringId("Active",true),6);
    sub_001b9a0(&g_1600e40,name,"Fail",sub_0656a70,StringToStringId("Fail",true),0);
    sub_001b9a0(&g_1600e60,name,"Complete",sub_0656d30,StringToStringId("Complete",true),6);
}


// @func 0x00655b80
void sub_0655b80(Process* p) {
    if (!at<U16>(task631(p),0x66)) {
        sub_0072f20(g_15198f8,sub_0836190(task631(p)));
        sub_0610ce0(g_15ff120);
    }
    bool continuing=sub_0836730(task631(p)) || sub_0836450(task631(p));
    bool start=at<U16>(task631(p),0x66)!=0;
    if (!start && !continuing) sub_0072ad0(g_15198f8);
    if (start || !at<U32>(g_15198f8,8)) sub_0072890(g_15198f8);
    if (U32 id=at<U32>(task631(p),16)) sub_0651980(id);
    auto owner=at<void*>(task631(p)->m_pDef,0x30);
    auto story=owner==sub_0834ea0(g_164a780,0xd45f3154)?g_1647ac4:g_1647ac0;
    U32 counters[]={task631(p)->m_kind,0};
    auto graph=sub_0834f10(g_164a780);
    if (story.m_value==g_1647ac4.m_value) graph=sub_0834ea0(g_164a780,0xd45f3154);
    sub_0832f40(graph,sub_0653d40,counters,false);
    sub_0020ba0();
    sub_070bc10(&g_1622210);
    sub_0838460(p);
    at<U32>(p,0xec)=at<U32>(p->field_b0,16);
    g_158d680[0xd84]=1;
    if (task631(p)->m_flags88&0x80000000) sub_0310140(g_158d680,0x4f8b2d08);
    auto link=sub_08360e0(task631(p));
    if (!link || !(link->field_3c&8)) at<U32>(g_15761d0,0x28c)=0;
}
static void fact631(FactDictionary* dict,U32 key,U32 value,U32 type=3) {
    Unk_BoxedValue v={value,0,type};
    FactEntry entry(key,v);
    sub_0007480(dict,&entry);
}

// @func 0x00656330
void sub_0656330(Unk_ProcessStateObj* s) {
    sub_0838d20(s);
    auto& frames=at<I32>(s,24);
    if (frames>0 && !--frames && !sub_0836730(task631(s->m_pOwner)) && !sub_0836450(task631(s->m_pOwner))) {
        Unk_GameTaskMgrLock lock;
        sub_0653570(1,g_1600b80,g_1600b88,g_1600b90,g_1600b98,g_1600ba0,g_1600ba8);
    }
    if (auto dict=sub_077c310(g_1643645,0x27e5a0d9)) {
        auto t=task631(s->m_pOwner);
        fact631(dict,0x784c39f9,t?t->m_id:0);
        fact631(dict,0x3da64e6a,t?t->m_kind:0);
        fact631(dict,0xe1a8c886,t&&t->m_pDef?at<U32>(t->m_pDef,8):0);
        fact631(dict,0x19c6fa58,vf<bool>(g_156a488,0x50),1);
    }
}

// @func 0x00656620
void sub_0656620(Unk_ProcessStateObj* s,Unk_Event* event) {
    sub_0838c00(s,event);
    U32 msg=event->m_message;
    switch (msg) {
    case 0x542b011e: case 0x4260f551: case 0x52c29022: case 0x0f7ea115: case 0x7643efc8:
        sub_0834f10(g_164a780);
        for (auto t=sub_0834370(g_164a780);t;t=sub_0835930(g_164a780,t))
            sub_04f4bd0(g_15eed78,1,msg,0);
        break;
    case 0x6de35548:
    case 0x31b2dbdf: {
        int flag=msg==0x6de35548?0xf1:0xf2;
        if ((flag==0xf1 && !g_15761d0[32]) || at<U8>(s->m_pOwner,flag)) break;
        auto obj=(Process*)sub_07dbfd0(Unk_ProcessFromHandle(event->m_senderRec,event->m_senderPid));
        Unk_ProcessHandle parent={};
        if (obj) parent={obj->m_pHandle,obj->field_8c};
        alignas(16) U8 info[0x220];
        sub_0702e10((Unk_SfxSpawnInfo*)info,0xfb9806bb,parent,0,0,3);
        sub_0a80bb0((Unk_ProcessSpawnInfo*)info,nullptr);
        at<U8>(s->m_pOwner,flag)=1;
        break;
    }
    }
}
static Process* sound631(U32 flags) {
    alignas(16) U8 info[0x220];
    sub_07033f0(info,g_1600b74,flags);
    return sub_0a80bb0((Unk_ProcessSpawnInfo*)info,nullptr);
}

// @func 0x00656ae0
void sub_0656ae0(Unk_ProcessStateObj* s) {
    at<U16>(s,24)=0;
    if (auto sound=sound631(8)) vf<void>(sound,0x1a0,10.f);
    sub_031bfc0(g_158d680+16);
    sub_0838ff0(s);
}

// @func 0x00656b60
void sub_0656b60(Unk_ProcessStateObj* s) {
    auto p=s->m_pOwner;
    float f=sub_0bc8b20(0);
    if (!at<U8>(s,25) && f<=0 && at<U8>(p,0xe2)) {
        I32 ticks=I32((vf<float>(p,0x1d0)-1.f)*300.f);
        if (sub_0a7ddf0(p,&ticks)) {
            sound631(0);
            at<U8>(s,25)=1;
        }
    }
    if (f>=1.f && !at<U8>(s,24)) {
        at<U8>(s,24)=1;
        sub_00732c0(g_15198f8);
    }
    Unk_ScriptPointer ref={nullptr,-1,0xc33dfd56,nullptr};
    sub_002e8f0(&ref);
    auto settings=Unk_ScriptPointerGet(&ref);
    if (settings && sub_00727f0(g_15198f8)!=5) {
        auto channel=[settings](int off){return U8(I32(at<float>(settings,off)*128.f));};
        sub_0a4d160(0,channel(0xf4),channel(0xf8),channel(0xfc),4);
    }
    sub_08390d0(s);
}
U8 g_1600bf0,g_1600bf1;
static void complete631(U8& flag) {
    if (!flag || !GetPlayer(0)) return;
    alignas(16) U8 msg[0x9c0];
    sub_003c350(msg,0);
    at<void**>(msg,0)=vt_1476240+2;
    sub_0a7b8e0((BoundFrame*)(msg+0x880));
    memset(msg+0x8f0,0,0xc4);
    at<U32>(msg,0x86c)=0;
    at<U32>(msg,0x8e0)=1;
    auto& bits=at<U16>(msg,0x9b4);
    bits=(bits&0xfc00)|5;
    at<U32>(msg,0xb0)=1000000;
    at<U64>(msg,8)=0;
    at<U32>(msg,16)=at<U32>(msg,0xa4)=0;
    auto player=(Process*)GetPlayer(0);
    sub_003c800(msg,player?player->m_pHandle:nullptr,player?player->field_8c:0);
    flag=0;
    sub_003c7e0(msg);
}

// @func 0x00656d60
void sub_0656d60(Process* p) {
    complete631(g_1600bf0);
    if (sub_0a802a0(p,&g_1600e60) && GetPlayer(0)) at<U32>(GetPlayer(0),0x136c)=4;
    complete631(g_1600bf1);
}

static void npcInventory631(U8* data,bool alternate) {
    if (alternate) {
        Unk_NpcManagerAccessC access;
        sub_00c9b30(access.m_pMgr,data);
    } else {
        Unk_NpcManagerAccessB access;
        sub_00c9c70(access.m_pMgr,data);
    }
}
static U32 treasure631(U32 i) { return *(U32*)sub_0069210(g_156abe0,i); }

// @func 0x00652400
void sub_0652400(bool index,U32 id,bool alternate) {
    Unk_GameTaskMgrLock lock;
    RECON_ASSERT(allocated631(),check631,file631,"RememberCheckpoint",0x31a);
    U8* checkpoint=g_1600b80+index*0x58e0;
    if (auto player=(Process*)GetPlayer(0)) {
        I32 side=sub_04ab7a0(vf<U32>(player,0x260));
        auto active=checkpoint+0x560*side;
        snapshot631(player,active);
        copyInventory631(g_1600bb8,active);
        g_15203a0=side;
        npcInventory631(active,alternate);
        npcInventory631(checkpoint+0x560*(1-side),false);
    } else {
        if (g_15203a0!=-1) copyInventory631(checkpoint+0x560*g_15203a0,g_1600bb8);
        g_15203a0=-1;
        npcInventory631(checkpoint,false);
        npcInventory631(checkpoint+0x560,false);
    }
    memset(checkpoint+0x540,0,32);
    memset(checkpoint+0xaa0,0,32);
    for (U32 i=0;i<sub_00691f0(g_156abe0);++i) {
        U64 bit=U64(1)<<(i&63);
        if (sub_00692d0(g_156abe0,treasure631(i))) at<U64>(checkpoint,0x540+8*(i>>6))|=bit;
        if (sub_0069310(g_156abe0,treasure631(i))) at<U64>(checkpoint,0xaa0+8*(i>>6))|=bit;
    }
    sub_06d0760(&g_16107e8);
    sub_06d0710(g_1600b88+index,&g_16107e8);
    at<U32>(checkpoint,0x58d0)=id;
    {
        Unk_NpcManagerAccessC access;
        sub_00d50b0(access.m_pMgr,checkpoint+0xac0);
    }
    sub_00da590(&g_1575558,g_1600b90+index*0x2b30);
    sub_0650180(g_1600b98+index);
    sub_064ffa0(g_1600ba0+index);
    sub_064fd00(g_1600ba8+index);
}

// @func 0x00652f00
void sub_0652f00(I32 reset) {
    Unk_GameTaskMgrLock lock;
    if (reset==2) return;
    RECON_ASSERT(allocated631(),check631,file631,"RestoreCheckpoint",0x370);
    int index=reset==5;
    U8* checkpoint=g_1600b80+index*0x58e0;
    sub_0068450(g_156abe0);
    for (U32 i=0;i<sub_00691f0(g_156abe0);++i) {
        U64 bit=U64(1)<<(i&63);
        if (at<U64>(checkpoint,0x540+8*(i>>6))&bit) sub_0068510(g_156abe0,treasure631(i),false,true,false);
        if (at<U64>(checkpoint,0xaa0+8*(i>>6))&bit) sub_0068810(g_156abe0,treasure631(i),false,true,false);
    }
    sub_06d0710(&g_16107e8,g_1600b88+index);
    sub_00da730(&g_1575558,g_1600b90+index*0x2b30);
    if (sub_00727f0(g_15198f8)==5) at<U32>(checkpoint,0x58c0)=0;
    { Unk_NpcManagerAccessB access; sub_00d5610(access.m_pMgr,checkpoint+0xac0); }
    { Unk_NpcManagerAccessB access; sub_00d4210(access.m_pMgr); }
    { Unk_NpcManagerAccessB access; sub_00d4250(access.m_pMgr); }
    sub_0650240(g_1600b98+index);
    sub_0650080(g_1600ba0+index,reset);
    sub_064fda0(g_1600ba8+index,reset);
    copyInventory631(g_1600bb8,g_1600b80+0x58e0);
    g_15203a0=-1;
    if (index) sub_0653570(0,checkpoint,g_1600b88+1,g_1600b90+0x2b30,g_1600b98+1,g_1600ba0+1,g_1600ba8+1);
}
static Unk_ProcessHandle handle631(Process* p) {
    if (p) return {p->m_pHandle,p->field_8c};
    return {};
}
static void message631(Process* player,U32 msg,Unk_BoxedValue arg={}) {
    Unk_BoxedValue out,zero={};
    auto h=handle631(player);
    sub_0a71ca0(&out,nullptr,0,msg,h.m_pRec,h.m_id,&arg,&zero,&zero,&zero);
}

// @func 0x006540c0
void sub_06540c0(Process* p,Unk_TaskNodeLink* link) {
    auto player=(Process*)GetPlayer(0);
    message631(player,(at<U8>(link,0x3e)&4)?0x343e5810:0x68c869ab);
    if (at<U8>(link,0x3f)&1) message631(player,0x668fb18f);
    Unk_BoxedValue arg;
    sub_0becb20((BoxedValue*)&arg,handle631(p));
    message631(player,0xff9959e6,arg);
    at<U8>(p,0xf0)=1;
}


// @func 0x006543c0
void sub_06543c0(Process* p,Unk_TaskNodeLink* link) {
    RECON_ASSERT(g_1600b80 && g_1600b88 && g_1600b90 && g_1600b98,
        "s_checkpoint && s_checkpointedSerialSaveData && s_checkpointedBodyManagerState && s_checkpointedGameClocks",
        file631,"SpawnPlayer",0x525);
    if (at<U8>(p,0xf0)) return;
    Unk_GameTaskMgrLock lock;
    __atomic_exchange_n(&g_1600e10,(void*)1,__ATOMIC_SEQ_CST);
    int index=!(sub_0836730(task631(p)) || sub_0836450(task631(p)));
    auto data=g_1600b80+index*0x58e0;
    if (g_1600bc0 || (task631(p)->m_flags88&8)) {
        for (int i=0;i<2;++i) {
            if (vf<bool>(g_156a488,0x50)) sub_0650d10(g_1600b80+i*0x58e0,link);
            else sub_0650a30(g_1600b80+i*0x58e0,link);
            sub_0650ba0(g_1600b80+i*0x58e0+0x560,link);
        }
        g_1600bc0=false;
    }
    if (auto spawner=sub_07a0730(g_1524a70.field_48,link->field_00)) {
        data=g_1600b80+index*0x58e0+0x560*sub_04ab7a0(sub_04ab770(spawner));
        RECON_ASSERT(task631(p),"m_gameTaskSubnode",file631,"SpawnPlayer",0x551);
    }
    if (valid631(sub_04ab7e0(0,link,data))) {
        sub_0a44aa0((Unk_Joypad*)&((const Pads631*)g_156a480)->pads[2],true,1);
        sub_0a44aa0((Unk_Joypad*)&((const Pads631*)g_156a480)->pads[3],true,1);
        vf<void>(p,0x1f8,link);
        auto player=(Process*)GetPlayer(0);
        sub_06d0860(&g_16107e8);
        const auto& flags=at<U32>(link,0x3c);
        if (flags&0x4000) message631(player,0xf94e2f06,{0,0,1});
        if (flags&0x2000000) message631(player,0x932bbb7e);
        if (flags&0x8000000) message631(player,0xbfa55ea9);
        if (flags&0x10000000) message631(player,0x73ffbd7f);
        if (flags&0x3c0) message631(player,0xd839ac60,{flags,0,3});
        if (flags&0x400) message631(player,0xf8691234);
    }
    __atomic_exchange_n(&g_1600e10,nullptr,__ATOMIC_SEQ_CST);
}
static Process* lookup631(U32 name) {
    auto slot=sub_0654b10(name,false);
    return slot?Unk_ProcessFromHandle(slot->handle.m_pRec,slot->handle.m_id):nullptr;
}
static void position631(Process* npc) {
    Locator loc;
    U32 id=at<U32>(npc,0xa8);
    {
        Unk_GameTaskMgrLock lock;
        U8* data=g_1600b80;
        if (!at<U32>(data,0x4c4)) data+=0x560;
        if (!data[0x4c0]) return;
        U32 count=at<U32>(data,0x4c4);
        U32 i=0;
        while (i<count && at<U32>(data,0x530+4*i)!=id) ++i;
        if (i==count) return;
        loc=at<Locator>(data,0x4d0+32*i);
    }
    BoundFrame frame(at<BoundFrame>(npc,0xd0));
    frame.SetLocatorWs(loc);
    vf<void>(npc,0x9f0,&frame);
}
static Process* spawnNpc631(EntitySpawner* spawner,U32 name,Unk_TaskNodeLink* link) {
    bool special=at<I16>(link,0x3c)<0 && name==0x14fef648;
    Unk_NpcManagerAccessC access;
    if (auto npc=sub_00d2690(access.m_pMgr,at<U32>(spawner,0x40))) return npc;
    if (auto npc=sub_00fd210(g_1575e50,name)) return (Process*)npc;
    Unk_SpawnInfo_14ed1f0 info(spawner);
    if (!sub_0795990(spawner,0) || (at<U16>(spawner,0x50)&8)) {
        sub_0776d40(&g_1642b90,"npc spawner for %s not found: %s\n","",at<const char*>(spawner,0x20));
        return nullptr;
    }
    // NpcSpawnInfo scratch. Nested constructors are inlined at 0x6550e3.
    alignas(16) U8 args[0x9e0]={};
    sub_0bee270((ResolvedLook*)(args+0x98));
    at<I32>(args,0x778)=-1;
    args[0x77c]=sub_0062b40();
    at<float>(args,0x7ac)=1;
    zone631(args+0x7c0);
    frame631(args+0x870);
    at<I32>(args,0x90)=-1;
    at<I16>(args,0x86)=-1;
    setupNpc631(args,&info);
    if (!at<U32>(args,12)) {
        sub_0776d40(&g_1642b90,"npc spawner %s doesn't provide an archetype name -- assuming default",at<const char*>(spawner,0x20));
        at<U32>(args,12)=0xf19e22dc;
    }
    auto& bits=at<U16>(args,0x88);
    bits=(bits&0xfff1)|(special?4:0);
    auto npc=(Process*)sub_07dbfd0(sub_0796530(spawner,args,nullptr,1,0,~0u));
    if (npc) {
        if (name==0x1537bd2d && (at<U8>(link,0x3f)&4)) message631(npc,0x5a1263f6,{0xc4e4639b,0,3});
        if (at<U8>(npc,0x494)&2) position631(npc);
    }
    return npc;
}
static void spawnMount631(U32 id,U32 flags,Process* companion) {
    if (auto player=GetPlayer(0)) if (vf<void*>(at<void*>(player,0x1180),0x88)) return;
    auto spawner=sub_07a0730(g_1524a70.field_48,id);
    if (!spawner || !sub_0795990(spawner,0) || (at<U16>(spawner,0x50)&8)) return;
    Unk_SpawnInfo_14ed1f0 info(0x728ba795u);
    info.field_10=g_1769bb0.field_c0;
    info.field_58=spawner;
    auto mount=sub_0a80bb0(&info,nullptr);
    if (!mount) return;
    sub_0a802f0(mount,0x71eea63a);
    ((NdGameObject*)mount)->sub_07cdd90(sub_0795d20(spawner));
    auto motion=at<void*>(mount,0x698);
    auto loc=at<BoundFrame>(at<void*>(motion,0xb8),0xd0).GetLocatorWs();
    auto q=(float*)&loc.m_rot;
    at<__m128>(motion,0x120)=_mm_setr_ps(2*(q[0]*q[2]+q[3]*q[1]),2*(q[1]*q[2]-q[3]*q[0]),
                                       1-2*(q[0]*q[0]+q[1]*q[1]),2*(q[1]*q[2]-q[3]*q[0]));
    auto player=GetPlayer(0);
    if (!player) return;
    vf<void>(at<void*>(player,0x1180),0xe8,mount);
    if (flags&0x1000) {
        ((NdGameObject*)player)->sub_07cdd90(sub_0795d20(spawner));
        vf<void>(at<void*>(player,0x1180),0x50,mount,2);
        vf<void>(player,0xab0);
    }
    if (companion) {
        Unk_BoxedValue out,zero={},arg,mode={(flags>>12)&1,0,3};
        sub_0becb20((BoxedValue*)&arg,handle631(mount));
        sub_0a71ca0(&out,nullptr,0,0xdba74b43,companion->m_pHandle,companion->field_8c,&arg,&mode,&zero,&zero);
    }
}

// @func 0x00654ea0
void sub_0654ea0(Process* p,Unk_TaskNodeLink* link) {
    U32 mount=0;
    bool missing=false;
    float progress=g_1526220;
    auto& list=at<Table631*>(link,0x40);
    if (list) for (I32 i=0;i<list->count;++i) {
        U32 name=at<U32>(list->entries,i*8);
        U32 id=at<U32>(list->entries,i*8+4);
        if (name==0x71eea63a) {
            mount=id;
            continue;
        }
        auto slot=sub_0654b10(name,true);
        if (!slot) {
            sub_0776d40(&g_1642b90,"out of continue spawner slots for '%s -- ask a programmer to increase the size of the array\n","");
            continue;
        }
        auto spawner=sub_07a0730(g_1524a70.field_48,id);
        if (!spawner) {
            missing=true;
            if (progress>.9f) sub_0776d40(&g_1642b90,"task continue spawner is missing for '%s\n","");
            continue;
        }
        slot->handle=handle631(spawnNpc631(spawner,name,link));
    }
    auto& flags=at<U32>(link,0x3c);
    auto companion=lookup631(0x14fef648);
    if (companion) message631(companion,(flags&0x80000)?0x343e5810:0x68c869ab);
    auto other=lookup631(0x1537bd2d);
    if (other && (flags&0x100000)) message631(other,0x343e5810);
    if (flags&6) vf<void>(p,GetPlayer(0)?0x1f8:0x200,link);
    if (mount && (companion || !(flags&0x2000))) spawnMount631(mount,flags,(flags&0x2000)?companion:nullptr);
    if (progress>.9f || !missing) at<U8>(p,0xe0)=1;
}
