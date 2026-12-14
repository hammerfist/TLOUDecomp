// new-process.cpp
//
// TU 1221, 3 functions, 0x00a809d0 .. 0x00a815db.
// File-name evidence: the __FILE__ string
//   'c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/process/new-process.cpp'
//
// SpawnProcess from the assert function string. Manager lock scopes match process-mgr.cpp.
#include "unk/nd-tu-statics.h"

// @func 0x00a809d0 sym=_ZL11sub_0a809d0PcmPKcz
// @func 0x00a80a90 sym=_ZL11sub_0a80a90PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a809d0, sub_0a80a90)

#include "unk/process-spawn.h"
using namespace Spawn1221;
static const char spawnFile[]="c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/process/new-process.cpp";

// @func 0x00a80bb0
Process* sub_0a80bb0(Unk_ProcessSpawnInfo* info,void* errorOut)
{
    if (g_17152a0 || !info->Validate() || !info->m_pRecord) return nullptr;
    auto& mgr=g_1769bb0;
    auto type=(Unk_TypeRecord*)info->m_pRecord;
    Process* parent=info->field_10;
    if (!parent) {
        parent=GetContextProcess();
        if (parent==mgr.field_1b8) parent=mgr.field_c0;
    }
    auto heap=(RelocatableHeap*)info->m_pHeap;
    U64 size=info->field_40;
    Clock* clock=(Clock*)((U8*)g_1524a70.field_18+0x90);
    auto typeName=*(const char**)((U8*)type+0x70);
    RelocatableHeapRecord* block;
    {
        ScopedLock lock(mgr);
        if (++g_17717e4>g_17717e8) g_17717e8=g_17717e4;
        block=heap->AllocBlock(size,g_17717e1);
        if (!block && heap==mgr.field_1c0 && sub_0a7aff0(&mgr)) {
            auto second=(RelocatableHeap*)mgr.field_1c8;
            block=second->AllocBlock(size,g_17717e1);
            if (block) heap=second;
        }
        if (!block) {
            if (errorOut) *(I32*)errorOut=0xcf10004;
            const char* bar="========================================\n";
            sub_0c84610(6);
            sub_0c84a70("\n\nProcess List\n");
            sub_0c84610(6);
            sub_0c84a70(bar);
            sub_0a72cb0(heap,sub_0c845c0(6),0,0);
            sub_0c84610(6);
            sub_0c84a70(bar);
            sub_0c84610(6);
            sub_0c84a70("NewProcess: Not enough memory to spawn process %s, required %d bytes\n",typeName,int(size));
            return nullptr;
        }
    }

    Unk_AllocContext ctx;
    ctx.field_00=38;
    sub_0c7d170(&ctx);
    AllocatorHeap alloc(nullptr);
    if (g_17717e1) size=block->m_allocatedSize;
    alloc.sub_0c7ec20(block->m_pMem,size);
    PushAllocator((Unk_Allocator*)&alloc,"",0,"");
    U32 savedContext=g_1b5e3d0.field_00;
    if (mgr.field_05) g_1b5e3d0.field_00=38;
    Process* p=(Process*)sub_0bebbc0(type,nullptr,nullptr);
    if (!p) {
        ScopedLock lock(mgr);
        heap->sub_09881a0(block);
        PopAllocator();
        sub_0c84610(6);
        sub_0c84a70("NewProcess: g_typeFactory.Create() failed for type %s \n","");
        if (mgr.field_05) g_1b5e3d0.field_00=savedContext;
        return nullptr;
    }
    RECON_ASSERT(p==(Process*)block->m_pMem,"pProcess == (Process*)pBlock->m_pMem",spawnFile,"SpawnProcess",289);
    p->field_28=typeName;
    p->field_30=info->m_type;
    p->field_38=type;
    p->field_70=uintptr_t(heap);
    block->m_pObject=(Unk_RelocatableObject*)p;
    p->m_pHandle=(Unk_ProcessHandleRec*)block;
    p->field_88=U32(size)-freeBytes(alloc);
    p->field_b0=clock;
    p->m_flags|=0x4010;
    auto name=info->vf_00(typeName);
    RECON_ASSERT(name!=nullptr,"strName != NULL",spawnFile,"SpawnProcess",304);
    sub_0a6ef30(p,name);
    p->m_flags=(p->m_flags&0xfffbffff)|((info->field_48&1)<<18);
    p->m_flags=(p->m_flags&0xfeffffff)|((info->field_48&2)<<23);
    U64 bytes=(U64(p->vf_80())+15)&~U64(15);
    if (bytes) {
        auto state=p->field_90=new Unk_ProcessState{};
        state->m_stateAllocSize=U16(bytes);
        state->field_20=new U8[bytes];
    }
    {
        ScopedLock lock(mgr);
        p->ChangeParentProcess(parent);
    }
    auto previous=GetContextProcess();
    sub_0a7e220(p,"",0,"");
    p->field_80=p->vf_170();
    I32 result=p->vf_60(info);
    if (result<=0 && p->field_80) {
        result=((ProcessSnapshot*)p->field_80)->vf_00(p);
        if (result<=0 && p->field_80) p->RefreshSnapshot((ProcessSnapshot*)p->field_80);
    }
    if (result<=0) result=p->vf_68(info);
    if (result>0) {
        if (!sub_0a7de90(p)) sub_0a7f2f0(p,sub_0c86840(&result));
        if (errorOut) *(I32*)errorOut=result;
    } else if (p->field_90) {
        p->vf_70();
        if (!sub_0a7de90(p)) sub_0a7f2f0(p,"Missing go");
    }
    if (previous) sub_0a7e220(previous,"",0,"");
    p->field_88=block->m_allocatedSize-freeBytes(alloc);
    {
        ScopedLock lock(mgr);
        heap->sub_09882c0(block,p->field_88);
        RECON_ASSERT(g_17717e4>0,"g_newProcessReentrantDepth > 0",spawnFile,"SpawnProcess",426);
        --g_17717e4;
    }
    p->m_flags|=0x2000;
    alloc.vf_10();
    if (mgr.field_05) g_1b5e3d0.field_00=savedContext;
    PopAllocator();
    p->m_flags&=~0x10;
    if (p->m_flags&6) return nullptr;
    mgr.OnProcessSpawned(p);
    return p;
}
