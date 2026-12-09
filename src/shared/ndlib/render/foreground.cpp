// shared/src/ndlib/render/foreground.cpp (TU 1258, 0xac59e0..0xac5d71, 5 functions).
// Reconstruction by opus55-nav-1.  Path from the assert strings.
//
// The foreground instance table: up to kMaxInstances (0x2000) render instances (0x3f0 bytes
// each, fg-instance.cpp) allocated from a temporary 'FgData' heap, plus an 'FgInstanceData'
// pool sized from what the heap used.
//
// Names with image evidence: Init (assert function name, expression
// 'kMaxInstances > m_maxInstances'), m_maxInstances, kMaxInstances.  The class name is a
// placeholder.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/startup.h"                                // PushAllocator, PopAllocator, MakeThreadSafe, sub_0c7d010
#include "../../corelib/memory/allocator-heap.h"        // AllocatorHeap, Unk_AllocatorPool_14f47b0

#define FOREGROUND_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/foreground.cpp"

// @func 0x00ac59e0 sym=_ZL11sub_0ac59e0PcmPKcz
// @func 0x00ac5aa0 sym=_ZL11sub_0ac5aa0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0ac59e0, sub_0ac5aa0)

void* sub_0c814f0(size_t bytes, uint32_t id);   // operator new[] (memory-map id overload)

// Render instance (fg-instance.cpp), 0x3f0 bytes, 16-byte aligned.
struct __attribute__((aligned(16))) Unk_FgInstance
{
    U8 m_bytes[0x3f0];
    Unk_FgInstance();       // 0xafb070
    ~Unk_FgInstance();      // not called here; makes the array cookie appear [I]
};
void sub_0afb870(Unk_AllocatorPool_14f47b0* pPool);   // fg-instance.cpp: registers the instance pool [I]

static const U32 kMaxInstances = 0x2000;

class Unk_Foreground
{
public:
    Unk_Foreground();
    void Init(U32 maxInstances);

    struct Head
    {
        void*           m_table[0x80];  // +0x000
        Unk_FgInstance* m_pInstances;   // +0x400
    };
    Head                      m_head;           // +0x000
    U32                       m_maxInstances;   // +0x408
    Unk_AllocatorPool_14f47b0 m_pool;           // +0x410 'FgInstanceData'
    void*                     m_4e0 = NULL;     // +0x4e0
};

// @func 0x00ac5bc0
Unk_Foreground::Unk_Foreground()
    : m_head(), m_pool("FgInstanceData")
{
    memset(m_head.m_table, 0, sizeof(m_head.m_table));
}

// @func 0x00ac5c10
// Name: Init [string-evidence: assert function name, expression 'kMaxInstances > m_maxInstances'].
void Unk_Foreground::Init(U32 maxInstances)
{
    m_maxInstances = maxInstances;
    RECON_ASSERT(kMaxInstances > m_maxInstances, "kMaxInstances > m_maxInstances",
                 FOREGROUND_FILE, "Init", 0x1a);

    AllocatorHeap heap("FgData");
    void* mem = sub_0c814f0(sub_0c7d010(0x39), 0x39);
    heap.sub_0c7ec20(mem, sub_0c7d010(0x39));
    PushAllocator((Unk_Allocator*)&heap, "", 0, "");

    m_head.m_pInstances = new Unk_FgInstance[m_maxInstances];

    U32 size = heap.vf_98();
    m_pool.vf_e0(new U8[size], size);
    MakeThreadSafe((Unk_c7e4c0_this*)&m_pool);
    sub_0afb870(&m_pool);
    PopAllocator();
}

// @func 0x00ac5d70
// Empty (called from RebuildForegroundKdTree).  UNRESOLVED: role and class.
void sub_0ac5d70()
{
}
