#include "unk/simple-manager.h"
#include <stddef.h>
// 512 spatial grid entries. The high bit of the lock excludes new readers.

namespace {
struct Member704 {
    Unk_ProcessHandleRec* rec;
    U32 id,pad;
    Unk_GridCellKey key;
    U8 faction;
    U8 pad19[7];
    Unk_Vec4 position,motion;
    U32 flags;
    float a,b;
};
struct Registry704 { Member704 entries[512]; SimpleGridHash* grid; };
static_assert(offsetof(Registry704,grid)==0xa000,"grid offset");
static Registry704* registry704(void* p) {return (Registry704*)p;}
struct Write704 {
    Write704() {
        while(!__sync_bool_compare_and_swap(&g_161f5b0,0,1ull<<63)) {}
        __builtin_ia32_lfence();
    }
    ~Write704() {
        __builtin_ia32_sfence();
        __atomic_exchange_n(&g_161f5b0,0,__ATOMIC_SEQ_CST);
    }
};
static void reset704(Member704& e) {e.rec=nullptr;e.id=0;e.flags=0;}
static Unk_Vec4 position704(Character* n) {
    return ((BoundFrame*)((U8*)n+0xd0))->GetLocatorWs().m_pos;
}
static void sample704(Member704& e,Character* n,float a,float b) {
    e.position=position704(n);
    e.motion=*(Unk_Vec4*)((U8*)n+0x230);
    e.a=a;
    e.b=b;
}
}

// @func 0x006df390
void sub_06df390(void* p) {
    auto r=registry704(p);
    for(auto& e:r->entries) reset704(e);
    if(r->grid) r->grid->ClearNoLock();
}

// @func 0x006df310
void sub_06df310(void* p) {
    auto r=registry704(p);
    for(auto& e:r->entries) {e.rec=nullptr;e.id=0;e.faction=0xff;}
    r->grid=nullptr;
    sub_06df390(p);
}

// @func 0x006df3e0
void sub_06df3e0(void* p) {
    auto grid=new SimpleGridHash;
    grid->m_table.m_numBuckets=0;
    grid->m_table.m_initialized=false;
    grid->m_table.m_buckets=nullptr;
    grid->m_table.m_pDeadList=nullptr;
    grid->m_usedCells.m_pWords=nullptr;
    grid->m_usedCells.pad_14=0;
    grid->m_usedCells.m_numWords=0;
    grid->m_usedCells.m_maxBitCount=grid->m_usedCells.m_roundedBitCount=0;
    registry704(p)->grid=grid;
    grid->InitNoLock(512);
}

// @func 0x006df430
void sub_06df430(void* p) {
    Write704 lock;
    sub_06df390(p);
}

// @func 0x006df4b0
void sub_06df4b0(void*) {
    U64 readers;
    do {readers=__atomic_load_n(&g_161f5b0,__ATOMIC_RELAXED)&0x7fffffffffffffffull;}
    while(!__sync_bool_compare_and_swap(&g_161f5b0,readers,readers+1));
    __builtin_ia32_lfence();
}

// @func 0x006df4f0
void sub_06df4f0(void*) {
    __builtin_ia32_sfence();
    __sync_fetch_and_sub(&g_161f5b0,1);
}

// @func 0x006df720
Process* sub_06df720(void* p,U32 i) {
    auto& e=registry704(p)->entries[i];
    // Q14: Check the record before loading its ID to match the early exit.
    return (e.rec ? Unk_ProcessFromHandle(e.rec,e.id) : nullptr);
}

// @func 0x006df500
U32 sub_06df500(void* p,Character* n,float a,float b) {
    Write704 lock;
    int index=-1;
    auto invalid=g_15204e0;
    for(int i=0;i<512;i++) {
        auto other=sub_06df720(p,i);
        if(other && other==(Process*)n) return invalid;
        if(!other && index==-1) index=i;
    }
    if(index<0) return invalid;
    auto r=registry704(p);
    auto& e=r->entries[index];
    e.rec=((Process*)n)->m_pHandle;
    e.id=((Process*)n)->field_8c;
    auto key=sub_06de950(Unk_GridVec(position704(n).m));
    r->grid->MoveMember(index,nullptr,key);
    e.key=key;
    e.faction=((U8*)n)[0x178];
    e.flags=*(U32*)((U8*)n+0xa8);
    sample704(e,n,a,b);
    return index;
}

// @func 0x006df7b0
void sub_06df7b0(void* p,Character* n,U32 index) {
    Write704 lock;
    // Looked up with a signed index here, not through sub_06df720 [V 0x6df7e9].
    auto r=registry704(p);
    auto& e=r->entries[(I32)index];
    auto proc=Unk_ProcessFromHandle(e.rec,e.id);
    if(!proc || proc!=(Process*)n) return;
    r->grid->RemoveMember(index,e.key);
    reset704(e);
}

// @func 0x006df8e0
Process* sub_06df8e0(void* p,U32 index) {
    sub_06df4b0(p);
    auto proc=sub_06df720(p,index);
    sub_06df4f0(p);
    return proc;
}

// @func 0x006df9b0
Process* sub_06df9b0(void* p,U32 index) {
    sub_06df4b0(p);
    auto proc=index==g_15204e0?nullptr:sub_06df720(p,index);
    sub_06df4f0(p);
    return proc;
}

// @func 0x006dfaa0
void* sub_06dfaa0(void* p,U32 index) {
    sub_06df4b0(p);
    sub_06df4f0(p);
    return registry704(p)->entries+index;
}

// @func 0x006dfb00
void* sub_06dfb00(void* p,U32 index) {
    sub_06df4b0(p);
    auto e=index==g_15204e0?nullptr:registry704(p)->entries+(I32)index;
    sub_06df4f0(p);
    return e;
}

// @func 0x006dfb70
bool sub_06dfb70(void* p,I32 index,Unk_GridCellKey* out) {
    sub_06df4b0(p);
    if(index>=0 && out) *out=registry704(p)->entries[index].key;
    sub_06df4f0(p);
    return index>=0;
}

// @func 0x006dfbe0
bool sub_06dfbe0(void* p,Character* n,U32 index,float a,float b) {
    Write704 lock;
    auto proc=sub_06df720(p,index);
    if(!proc || proc!=(Process*)n) return false;
    auto r=registry704(p);
    auto& e=r->entries[index];
    auto key=sub_06de950(Unk_GridVec(position704(n).m));
    if(!(e.key==key)) {
        r->grid->MoveMember(index,&e.key,key);
        e.key=key;
    }
    sample704(e,n,a,b);
    return true;
}

// @func 0x006dfda0
void sub_06dfda0() {
    sub_06df310(g_16155a0);
    __atomic_exchange_n(&g_161f5b0,0,__ATOMIC_SEQ_CST);
}
