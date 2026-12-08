// Reconstruction of TU 1403 (0xc024c0..0xc02d06, 12 functions).
// Original path (assert __FILE__ string in the image):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/util/finite-state-machine.cpp
//
// A state machine (vtable vt_14f2948: D1, D0, relocate) that builds its current state
// object in place inside a private buffer of m_stateAllocSize bytes: SwitchToNewState
// wraps the buffer in a temporary AllocatorHeap, pushes it on the allocator stack and
// calls the pending descriptor's create function.  State arguments are double
// buffered (m_pNextArg -> m_pArg on switch).
// Names with evidence (assert function-name strings): InitRaw, SwitchToNewState,
// SetupNextState; GetMaxAllocSize appears in InitRaw's assert expression.  The class
// name is UNRESOLVED (Unk_Fsm_14f2948); see unk/ndlib-util.h for the layout.

#include <stdint.h>
#include <stddef.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/startup.h"
#include "unk/corelib-memory.h"
#include "unk/memory.h"
#include "unk/nd-tu-statics.h"
#include "unk/ndlib-util.h"
#include "../../corelib/memory/allocator-heap.h"

static const char kThisFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/util/finite-state-machine.cpp";

void *operator new[](size_t size);           // 0xc81030
void *sub_0c810b0(size_t size, uint32_t align);   // 0xc810b0 (memory-new-malloc-ps4.cpp)

// @func 0x00c024c0 sym=_ZL11sub_0c024c0PcmPKcz

// @func 0x00c02580 sym=_ZL11sub_0c02580PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c024c0, sub_0c02580)

// @func 0x00c026a0 sym=_ZN15Unk_Fsm_14f2948D1Ev
// @func 0x00c02730 sym=_ZN15Unk_Fsm_14f2948D0Ev
// D1 complete / D0 deleting destructor of vt_14f2948: destroy the current state.
Unk_Fsm_14f2948::~Unk_Fsm_14f2948()
{
    sub_0c026f0();
}

// @func 0x00c026f0
// Exits and destroys the current state (if any); remembers its +0x10 value.
void Unk_Fsm_14f2948::sub_0c026f0()
{
    if (m_pState) {
        m_pPrevState = m_pState->field_10;
        m_pState->vf_20();
        m_pState->~Unk_FsmState();
        m_pState = NULL;
        m_argSize = 0;
    }
}

// @func 0x00c02780
// Name: InitRaw's assert expression.  State size rounded up to 16 plus two argument buffers.
uint32_t GetMaxAllocSize(uint32_t maxStateSize, uint32_t maxArgSize)
{
    return ((maxStateSize + 15) & ~15u) + maxArgSize * 2;
}

// @func 0x00c02790
void Unk_Fsm_14f2948::InitRaw(void *owner, uint32_t maxStateSize, size_t maxArgSize)
{
    m_owner = owner;
    size_t stateAllocSize = ((size_t)maxStateSize + 15) & ~(size_t)15;
    if (stateAllocSize) {
        RECON_ASSERT(stateAllocSize <= 0xFFFF, "stateAllocSize <= 0xFFFF", kThisFile, "InitRaw", 0x27);
        m_stateAllocSize = (uint16_t)stateAllocSize;
        m_pStateBuf = new uint8_t[stateAllocSize];
    }
    if (maxArgSize) {
        m_pArg = (uint8_t *)sub_0c810b0(maxArgSize, 1);
        m_pNextArg = (uint8_t *)sub_0c810b0(maxArgSize, 1);
    } else {
        m_pArg = NULL;
        m_pNextArg = NULL;
    }
    size_t paramAllocSize = maxArgSize;
    m_argBufAllocSize = maxArgSize;
    m_argSize = 0;
    m_nextArgSize = 0;
    RECON_ASSERT(stateAllocSize + paramAllocSize * 2 == GetMaxAllocSize(maxStateSize, (uint32_t)maxArgSize),
                 "stateAllocSize + paramAllocSize * 2 == GetMaxAllocSize(maxStateSize, maxArgSize)",
                 kThisFile, "InitRaw", 0x3d);
}

// Moves a pointer that lies inside [lo, hi) by delta.  INFERRED inline helper.
template <typename T>
static inline void RelocatePtr(T *&p, intptr_t delta, const void *lo, const void *hi)
{
    if ((const void *)p < hi && (const void *)p >= lo && p != NULL)
        p = (T *)((uint8_t *)p + delta);
}

// @func 0x00c028a0
// vt_14f2948 slot +0x10: relocate after the owning memory moved by delta.
// The current state relocates itself before m_pState is adjusted.
void Unk_Fsm_14f2948::sub_0c028a0(intptr_t delta, const void *lo, const void *hi)
{
    RelocatePtr(m_owner, delta, lo, hi);
    RelocatePtr(m_pStateBuf, delta, lo, hi);
    if (m_pState)
        m_pState->vf_10(delta, lo, hi);
    RelocatePtr(m_pState, delta, lo, hi);
    RelocatePtr(m_pArg, delta, lo, hi);
    RelocatePtr(m_pNextArg, delta, lo, hi);
}

// @func 0x00c02960
// Applies a pending state switch (61 callers).
void Unk_Fsm_14f2948::sub_0c02960()
{
    if (m_pNextState) {
        sub_0c026f0();
        SwitchToNewState();
    }
}

// @func 0x00c029c0
void Unk_Fsm_14f2948::SwitchToNewState()
{
    AllocatorHeap allocInst(NULL);
    allocInst.sub_0c7ec20(m_pStateBuf, m_stateAllocSize);
    PushAllocator((Unk_Allocator *)&allocInst, "", 0, "");
    uint32_t numAllocators = GetAllocatorStackDepth();

    m_pState = m_pNextState->create(m_pNextState, m_pStateBuf);
    m_stateSize = 0;
    m_pState->m_owner = m_owner;
    m_pState->vf_28();
    m_pNextState = NULL;

    if (m_nextArgSize) {
        memcpy(m_pArg, m_pNextArg, m_argBufAllocSize);
        memset(m_pNextArg, 0, m_argBufAllocSize);
    } else {
        memset(m_pArg, 0, m_argBufAllocSize);
    }
    m_argSize = m_nextArgSize;
    m_nextArgSize = 0;
    m_pState->vf_18();

    // Inline HeapArena::GetFreeSize (.\corelib/memory/heaparena.h line 0xbd).
    HeapArena *arena = allocInst.sub_0c7ebb0();
    RECON_ASSERT(arena->field_08 >= arena->m_pTop, "GetStackCurrent() >= GetHeapCurrent()",
                 ".\\corelib/memory/heaparena.h", "GetFreeSize", 0xbd);
    uint32_t freeSize = (uint32_t)(arena->field_08 - arena->m_pTop);
    m_stateSize = (uint16_t)((m_stateAllocSize - freeSize + 3) & 0xfffc);
    RECON_ASSERT(m_stateSize <= m_stateAllocSize, "m_stateSize <= m_stateAllocSize", kThisFile,
                 "SwitchToNewState", 0xb3);
    RECON_ASSERT(GetAllocatorStackDepth() == numAllocators,
                 "Memory::GetAllocatorStackDepth() == numAllocators", kThisFile, "SwitchToNewState", 0xb6);
    Unk_Allocator *pAllocInst = PopAllocator();
    // UNRESOLVED: a NULL result also passes the check in the image.
    RECON_ASSERT(pAllocInst == NULL || pAllocInst == (Unk_Allocator *)&allocInst,
                 "pAllocInst == &allocInst", kThisFile, "SwitchToNewState", 0xba);
}

// @func 0x00c02bd0
// Queues `desc` unless a pending state of equal or better (lower) priority exists.
bool Unk_Fsm_14f2948::SetupNextState(const Unk_FsmStateDesc *desc, const void *pStateArg, size_t argSize)
{
    if (m_pNextState && desc->priority >= m_pNextState->priority)
        return false;
    m_pNextState = desc;
    RECON_ASSERTF(argSize <= m_argBufAllocSize, "argSize <= m_argBufAllocSize", kThisFile,
                  "SetupNextState", 0x65, "argSize = %d, m_argBufAllocSize = %d", argSize,
                  m_argBufAllocSize);
    m_nextArgSize = argSize <= m_argBufAllocSize ? argSize : m_argBufAllocSize;
    if (m_nextArgSize) {
        RECON_ASSERT(pStateArg, "pStateArg", kThisFile, "SetupNextState", 0x6a);
        memset(m_pNextArg, 0, m_argBufAllocSize);
        memcpy(m_pNextArg, pStateArg, m_nextArgSize);
    }
    return true;
}

// @func 0x00c02cf0
// Same priority test as SetupNextState, without side effects.  No callers.
bool Unk_Fsm_14f2948::sub_0c02cf0(const Unk_FsmStateDesc *desc) const
{
    if (m_pNextState == NULL)
        return true;
    return desc->priority < m_pNextState->priority;
}
