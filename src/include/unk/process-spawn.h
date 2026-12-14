#pragma once
#include "unk/process.h"
#include "unk/msg.h"
#include "unk/assert.h"
#include "unk/corelib-memory.h"
#include "../../shared/corelib/job/job-system.h"
#include "../../shared/corelib/memory/allocator-heap.h"
#include "../../shared/ndlib/memory/relocatable-heap.h"

extern bool g_17717e1;
extern I32 g_17717e4,g_17717e8;
Unk_Allocator* sub_0c7d170(const Unk_AllocContext*);
void sub_0a72cb0(void*,void*,int,int);
bool sub_0a7aff0(Unk_ProcessMgr*);

namespace Spawn1221 {
struct ScopedLock {
    Unk_ProcessMgr& mgr;
    static I64 owner() {
        I64 id=GetActiveJobId();
        if (id<0) {
            Unk_Thread t=GetCurrent();
            id=I64(uintptr_t(sub_0c823a0(&t)))|0x4000000000000000LL;
        }
        return id;
    }
    explicit ScopedLock(Unk_ProcessMgr& m):mgr(m) {
        I64 id=owner();
        while (mgr.m_lockOwner!=id && !__sync_bool_compare_and_swap(&mgr.m_lockOwner,(I64)0,id)) {}
        ++mgr.m_lockCount;
        __builtin_ia32_lfence();
    }
    ~ScopedLock() {
        __builtin_ia32_sfence();
        if (mgr.m_lockOwner==owner() && --mgr.m_lockCount==0)
            __sync_lock_test_and_set(&mgr.m_lockOwner,(I64)0);
    }
};
inline U32 freeBytes(AllocatorHeap& alloc) {
    auto ends=(uintptr_t*)alloc.sub_0c7ebb0();
    RECON_ASSERT(ends[1]>=ends[0],"GetStackCurrent() >= GetHeapCurrent()",
                 ".\\corelib/memory/heaparena.h","GetFreeSize",189);
    return U32(ends[1]-ends[0]);
}
}
