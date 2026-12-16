// t1ps4/src/game/ai/behavior/behavior-allocator.cpp (TU 136, 0x110d40..0x110ff3, 7 functions).
// Reconstruction by opus55-speech-1.  Path, the class name BehaviorAllocator, the
// function names Open / Close / FreeToMarker and the members capacityBytes,
// m_capacityBytes, m_marker and m_isOpen come from the assert strings.
//
// A bump allocator for AI behaviours: between Open() and Close() the free tail of its
// buffer is handed to a shared AllocatorHeap (g_1576e40) pushed on the allocator stack;
// Close() advances the marker by what was allocated and keeps a high-water mark.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"   // U8, U32
#include "unk/memory.h"    // HeapArena
#include "unk/startup.h"   // PushAllocator, PopAllocator
#include "../../../../shared/corelib/memory/allocator-heap.h"   // AllocatorHeap

#define BEHAVIOR_ALLOCATOR_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/behavior/behavior-allocator.cpp"

extern "C" void* memset(void* p, int c, size_t n);
extern "C" int __cxa_atexit(void (*fn)(void*), void* obj, void* dso);
extern uint8_t g_1520448[];   // __dso_handle

class BehaviorAllocator
{
public:
    BehaviorAllocator(U32 capacityBytes);
    void Relocate(intptr_t delta, const void* lo, const void* hi);
    void Open();
    void Close();
    void FreeToMarker(U32 marker);

    U8* m_pBuffer;              // +0x00 [V]
    U32 m_capacityBytes;        // +0x08 [V][N]
    U32 m_marker;               // +0x0c [V][N]
    U32 m_highWaterMark : 31;   // +0x10 [V] [I]
    U32 m_isOpen : 1;           //        bit 31 [V][N]
};

// The heap lent to behaviours while the allocator is open.  Internal: every reference in the
// image comes from this TU, and Close reaches it rip-relative (lea, no GOT) [V 0x110ecb].
static AllocatorHeap g_1576e40;

// @func 0x00110d40 sym=_ZN17BehaviorAllocatorC2Ej
// BehaviorAllocator (string-evidence, assert 'capacityBytes != 0' line 0x14).  Caller sub_00969d0.
BehaviorAllocator::BehaviorAllocator(U32 capacityBytes)
{
    m_capacityBytes = capacityBytes;
    m_highWaterMark = 0;
    m_isOpen = 0;
    RECON_ASSERT(capacityBytes != 0, "capacityBytes != 0", BEHAVIOR_ALLOCATOR_FILE, "BehaviorAllocator", 0x14);
    m_pBuffer = new U8[capacityBytes];
    memset(m_pBuffer, 0, capacityBytes);
    m_marker = 0;
}

// @func 0x00110dd0
// Relocate the buffer pointer when it lies in [lo, hi).  Caller sub_00bb520.
void BehaviorAllocator::Relocate(intptr_t delta, const void* lo, const void* hi)
{
    char* p = (char*)m_pBuffer;
    if (p < (char*)hi && p >= (char*)lo && p)
        m_pBuffer = (U8*)(p + delta);
}

// @func 0x00110df0
// Open (string-evidence, assert line 0x27).  Caller sub_010df00.
void BehaviorAllocator::Open()
{
    RECON_ASSERT(!m_isOpen && "BehaviorAllocator: Nested calls to Open().",
                 "!m_isOpen && \"BehaviorAllocator: Nested calls to Open().\"",
                 BEHAVIOR_ALLOCATOR_FILE, "Open", 0x27);
    m_isOpen = 1;
    g_1576e40.sub_0c7ec20(m_pBuffer + m_marker, m_capacityBytes - m_marker);
    PushAllocator((Unk_Allocator*)&g_1576e40, "", 0, "");
}

// @func 0x00110e80
// Close (string-evidence, asserts at lines 0x36 and 0x3c).  Caller ChangeChildBehavior.
void BehaviorAllocator::Close()
{
    RECON_ASSERT(m_isOpen && "BehaviorAllocator: Close() without Open().",
                 "m_isOpen && \"BehaviorAllocator: Close() without Open().\"",
                 BEHAVIOR_ALLOCATOR_FILE, "Close", 0x36);
    m_isOpen = 0;
    HeapArena* pArena = g_1576e40.sub_0c7ebb0();
    m_marker += (U32)(pArena->m_pTop - pArena->field_10);
    RECON_ASSERT(m_marker <= m_capacityBytes && "BehaviorAllocator: Impossible! Marker lies beyond available memory.",
                 "m_marker <= m_capacityBytes && \"BehaviorAllocator: Impossible! Marker lies beyond available memory.\"",
                 BEHAVIOR_ALLOCATOR_FILE, "Close", 0x3c);
    m_highWaterMark = m_highWaterMark > m_marker ? m_highWaterMark : m_marker;
    PopAllocator();
}

// @func 0x00110f60
// FreeToMarker (string-evidence, assert 'marker <= m_marker' line 0x45).
// Callers sub_010df00, sub_010dfa0.
void BehaviorAllocator::FreeToMarker(U32 marker)
{
    RECON_ASSERT(marker <= m_marker, "marker <= m_marker", BEHAVIOR_ALLOCATOR_FILE, "FreeToMarker", 0x45);
    m_marker = marker;
}

// @func 0x00110fb0
// Empty; no callers or references found.
void sub_0110fb0()
{
}

// @func 0x00110fc0 sym=_GLOBAL__sub_I_behavior_allocator.cpp
// Static initialiser: AllocatorHeap(NULL) for g_1576e40, destructor registered with atexit.
