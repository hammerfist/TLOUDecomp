// Shared provisional declarations for the corelib memory translation units
// (heaps, arenas, temp allocators).  NOT an original header.
//
// Owner: recon-d.  Other agents may append; keep declarations identical everywhere
// and keep edits small.  Layout notes give a confidence per field:
//   [V] read/written exactly as described by the machine code
//   [I] interpretation (role/type) inferred from behaviour
//   [N] member name is evidenced by assert/validation text in the image
#ifndef UNK_MEMORY_H
#define UNK_MEMORY_H

#include <stddef.h>
#include <stdint.h>

// ---------------------------------------------------------------------------
// Spin lock idiom (inlined into every bigmalloc function and the allocator base):
//
//   for (i = 1;; ++i) {                     ; cmp [p],0 / lock cmpxchg [p],-1
//       if (*p == 0 && CAS(p, 0, -1)) break;
//       if (i >= 0x2711) Thread::SleepMs(1); ; 0xc823f0
//       pause;
//   }
//   lfence
//   ...
//   sfence ; xchg [p], 0
//
// The original class / function names are UNRESOLVED.  0x2711 = 10001.
// ---------------------------------------------------------------------------
void sub_0c823f0(uint32_t ms);   // Thread::SleepMs (curated name, inferred); thread-ps4.cpp

// Lock object as embedded in the heaps (0x20 bytes): bigmalloc heap +0x50,
// HeapArena +0x30.  Constructors do `xchg [lock], 0` and clear +0x10; nothing
// in TUs 1503/1508 touches +0x08 / +0x18.  INFERRED size: the next members
// sit at lock+0x20 in HeapArena.
struct Unk_SpinLock
{
    volatile int64_t m_word;   // +0x00 0 free, -1 held   [V]
    uint64_t         pad_08;   // +0x08 not accessed
    uint64_t         field_10; // +0x10 zeroed by the owner's constructor [V]
    uint64_t         pad_18;   // +0x18 not accessed
};

static inline void Unk_SpinLockAcquire(volatile int64_t* pLock)
{
    for (uint64_t spins = 1;; ++spins) {
        if (*pLock == 0 && __sync_bool_compare_and_swap(pLock, (int64_t)0, (int64_t)-1))
            break;
        if (spins >= 0x2711)
            sub_0c823f0(1);
        __builtin_ia32_pause();
    }
    __builtin_ia32_lfence();
}

static inline void Unk_SpinLockRelease(volatile int64_t* pLock)
{
    __builtin_ia32_sfence();
    __sync_lock_test_and_set(pLock, (int64_t)0);   // xchg [p], 0
}

// ---------------------------------------------------------------------------
// bigmalloc.cpp (TU 1503): boundary-tag heap with an intrusive free list.
//
// Every block starts with a 16-byte header.  Free blocks extend it to the full
// node (0x20 bytes, `sizeof(Node)` in the assert text) with list links.
//
//   +0x00 int32  field_00   prevSize: signed size of the physically previous node,
//                           kSentinel for the first node            [V] [I name]
//   +0x04 int32  field_04   size: > 0 free, < 0 allocated (|size| includes the
//                           header), kSentinel for the end node      [V] [I name]
//   +0x08 uint32 m_magic    heap magic; 0 once merged into a neighbour [V] [N 'pNode->m_header.m_magic']
//   +0x0c uint32 field_0c   per-allocation user data (Set/GetUserDataForAllocation) [V]
//   +0x10 Node*  m_pNext    free list, next                         [V] [N 'm_freeList.m_pNext']
//   +0x18 Node*  field_18   free list, previous                     [V] [I]
//
// The user pointer of an allocated block is node + 0x10.  A free block must be
// followed by an allocated one (adjacent free blocks are always merged).
// The memory range ends with a 0x20-byte end node whose size is kSentinel;
// the free list starts at the heap object itself (m_freeList, a Node whose
// size is kSentinel) and is terminated by the end node.
// kSentinel = 0x4ababeef ('kSentinel' in the assert text).
// ---------------------------------------------------------------------------
enum { kBigMallocSentinel = 0x4ababeef };   // original: kSentinel [N]

struct Unk_BigMallocNodeHeader       // original member name 'm_header' [N]; type name UNRESOLVED
{
    int32_t  field_00;   // +0x00 prevSize
    int32_t  field_04;   // +0x04 size (sign = state)
    uint32_t m_magic;    // +0x08
    uint32_t field_0c;   // +0x0c user data
};

struct Unk_BigMallocNode              // original type name 'Node' [N] (sizeof(Node) == 0x20)
{
    Unk_BigMallocNodeHeader m_header; // +0x00
    Unk_BigMallocNode*      m_pNext;  // +0x10
    Unk_BigMallocNode*      field_18; // +0x18 prev
};

// Heap object, 0x70 bytes (embedded at +0x50 of the pool allocator, whose next
// member is at +0xc0).  Class name UNRESOLVED.
struct Unk_BigMallocHeap
{
    Unk_BigMallocNode m_freeList;       // +0x00 list head; header sizes = kSentinel  [V] [N]
    void*             field_20;         // +0x20 start of the managed memory          [V] [I]
    uint32_t          m_memSize;        // +0x28 size of the managed memory            [V] [N]
    uint32_t          m_freeSize;       // +0x2c sum of free node sizes (incl. headers) [V] [N 'FreeSize != m_freeSize']
    uint32_t          m_allocSize;      // +0x30 sum of allocated node sizes            [V] [N 'AllocSize != m_allocSize']
    uint32_t          m_overheadSize;   // +0x34 0x20 per free node, 0x10 per allocated [V] [N 'overheadSize != m_overheadSize']
    uint32_t          field_38;         // +0x38 high-water mark of m_allocSize        [V] [I]
    uint32_t          field_3c;         // +0x3c allocated node count + 1 (end node)    [V] [I 'Alloc node count']
    uint32_t          field_40;         // +0x40 free node count                        [V] [I 'Free alloc node count']
    uint32_t          m_magic;          // +0x44 random per Init (sub_0c6f800)          [V] [N 'm_magic']
    uint64_t          pad_48;           // +0x48 never accessed by TU 1503
    Unk_SpinLock      field_50;         // +0x50 lock                                   [V]
};

// Node visitor used by VisitAllNodes (0xc78a90).  Arguments from the call at 0xc78bd0:
//   pNode      node header address
//   size       |signed size word of the node|
//   unk3       constant 0x20 (INFERRED: sizeof(Node))
//   unk4       constant 0x10 (INFERRED: sizeof(m_header))
//   isFree     size word > 0
//   numFree    number of free nodes (counted before the walk)
//   numUsed    number of the other nodes
//   pUserData  passed through
typedef void (*Unk_BigMallocVisitFn)(void* pNode, uint32_t size, uint32_t unk3, uint32_t unk4,
                                     bool isFree, uint32_t numFree, uint32_t numUsed,
                                     void* pUserData);

void     sub_0c77780(Unk_BigMallocHeap* pHeap);                         // constructor (INFERRED)
void     sub_0c77810(Unk_BigMallocHeap* pHeap);                         // clear under the lock (INFERRED)
void     sub_0c77890(Unk_BigMallocHeap* pHeap);                         // destructor (INFERRED)
void     sub_0c778b0(Unk_BigMallocHeap* pHeap);                         // re-Init over the same block
void     sub_0c778d0(Unk_BigMallocHeap* pHeap, void* mem, uint32_t size);   // 'Init' (assert string)
Unk_BigMallocNode* sub_0c77a80(Unk_BigMallocHeap* pHeap, Unk_BigMallocNode* pNode); // next physical node
bool     IsValidPtr(Unk_BigMallocHeap* pHeap, void* p);                 // 0xc77aa0
bool     sub_0c77b30(Unk_BigMallocHeap* pHeap, void* p);                // p inside the managed range
void     SetUserDataForAllocation(Unk_BigMallocHeap* pHeap, void* p, uint32_t userData);   // 0xc77b50
uint32_t GetUserDataForAllocation(Unk_BigMallocHeap* pHeap, void* p);   // 0xc77c10
void*    sub_0c77cd0(Unk_BigMallocHeap* pHeap, int32_t size, uint32_t align, uint32_t userData); // allocate
void     sub_0c77f60(Unk_BigMallocHeap* pHeap);                         // validate (lock held)
Unk_BigMallocNode* sub_0c78450(Unk_BigMallocHeap* pHeap, Unk_BigMallocNode* pNode); // next physical node
void     sub_0c78470(Unk_BigMallocHeap* pHeap, void* p);                // free
Unk_BigMallocNode* sub_0c78620(Unk_BigMallocHeap* pHeap, Unk_BigMallocNode* pNode); // previous physical node
bool     sub_0c78640(Unk_BigMallocHeap* pHeap, void* p, int32_t newSize);   // resize in place
void*    sub_0c78920(Unk_BigMallocHeap* pHeap, void* p, int32_t newSize, uint32_t align); // realloc
uint32_t sub_0c789c0(Unk_BigMallocHeap* pHeap, void* p);                // size of an allocated block, else 0
uint32_t sub_0c78a00(Unk_BigMallocHeap* pHeap);                         // sum of free node sizes
void     VisitAllNodes(Unk_BigMallocHeap* pHeap, Unk_BigMallocVisitFn pCallback, void* pUserData); // 0xc78a90
Unk_BigMallocNode* sub_0c78c20(Unk_BigMallocHeap* pHeap, Unk_BigMallocNode* pNode); // next physical node
void     sub_0c78c40(bool ok, const char* msg, const void* pNode);      // validation check / report
Unk_BigMallocNode* sub_0c78d10(Unk_BigMallocHeap* pHeap, Unk_BigMallocNode* pNode); // previous physical node
void     sub_0c78d30(Unk_BigMallocHeap* pHeap);                         // validate under the lock
Unk_BigMallocNode* sub_0c78da0(Unk_BigMallocHeap* pHeap, Unk_BigMallocNode* pNode); // previous physical node
Unk_BigMallocNode* sub_0c78dc0(Unk_BigMallocHeap* pHeap, Unk_BigMallocNode* pNode); // next physical node
Unk_BigMallocNode* sub_0c78de0(Unk_BigMallocHeap* pHeap, Unk_BigMallocNode* pNode); // previous physical node

// ---------------------------------------------------------------------------
// heaparena.cpp (TU 1508): HeapArena.
// Class name: string-evidence ('HeapArena::Allocate: out of memory',
// 'HeapArena::ReallocTempStackMem: ...', 'HeapArena::FreeTempStackMem: ...').
//
// A two-ended linear arena over one block: Allocate() bumps m_pTop upwards
// from the start, the temp stack (AllocateTempStackMem and sub_0c7c520) grows
// downwards from the end.  Each temp-stack block is preceded by a 0x20-byte
// header holding the previous stack pointer, so blocks are freed LIFO.
// Size 0x60 (INFERRED: last member accessed at +0x58).
// ---------------------------------------------------------------------------
struct Unk_HeapArenaStackHeader        // 0x20 bytes below each temp-stack block
{
    uint32_t    field_00;   // +0x00 0xfeedfeed while valid                   [V]
    uint32_t    pad_04;
    uint8_t*    field_08;   // +0x08 stack pointer before this block          [V]
    const char* field_10;   // +0x10 source file of the allocation            [V] [I from messages]
    int32_t     field_18;   // +0x18 source line of the allocation            [V] [I from messages]
    uint32_t    pad_1c;
};

class HeapArena
{
public:
    HeapArena();                                                    // 0xc7c060 (INFERRED: constructor)
    void  sub_0c7c0f0();                                            // clear under the lock
    void  sub_0c7c170();                                            // reset: empty both ends
    void  sub_0c7c200(void* mem, uint32_t size);                    // set the block (INFERRED: Init)
    void  sub_0c7c2b0();                                            // empty body, no callers
    bool  sub_0c7c2c0(uint32_t size, uint32_t align) const;         // can Allocate() succeed
    // 0xc7c2f0.  Callers load (size, align, file, line, func) [V: AllocatorHeap::vf_48,
    // tu_1379, script-module]; the body never reads the last three.  Defaults are the
    // "" / 0 / "" literals every non-forwarding caller passes.
    void* Allocate(uint32_t size, uint32_t align, const char* file = "", int line = 0,
                   const char* func = "");
    void  sub_0c7c440();                                            // empty body (allocator slot +0x40)
    bool  sub_0c7c450(const void* p) const;                         // p in [base, m_pTop)
    bool  sub_0c7c460(const void* p) const;                         // p in [stack, end)
    bool  sub_0c7c480(const void* p) const;                         // p in [base, end)
    void  sub_0c7c4a0(void* pStack);                                // set the stack pointer
    void* sub_0c7c520(void** pOldStack, uint32_t size, uint32_t align);  // header-less stack allocation
    bool  sub_0c7c5d0(uint32_t size, uint32_t align) const;         // can AllocateTempStackMem() succeed
    void* AllocateTempStackMem(uint32_t size, uint32_t align, const char* file, int line);           // 0xc7c600
    void* ReallocTempStackMem(void* p, uint32_t size, uint32_t align, const char* file, int line);   // 0xc7c730
    void  FreeTempStackMem(void* p, const char* file, int line);    // 0xc7c920
    void  sub_0c7ca60(intptr_t delta, const void* lo, const void* hi);   // relocate pointers in [lo, hi)

    uint8_t*     m_pTop;          // +0x00 bottom-up allocation pointer      [V] [N 'm_pTop <= pNewTop']
    uint8_t*     field_08;        // +0x08 temp-stack pointer (top-down)     [V] [I]
    uint8_t*     field_10;        // +0x10 start of the block                [V] [I]
    uint64_t     field_18 : 2;    // +0x18 bits 0-1: flags; bit 0 = no out-of-memory message [V]
    uint64_t     field_18_size : 62; //    bits 2-63: block size              [V]
    uint64_t     field_20;        // +0x20 high-water mark of the used bytes (both ends) [V] [I]
    uint64_t     pad_28;          // +0x28 not accessed
    Unk_SpinLock field_30;        // +0x30 lock                              [V]
    uint64_t     field_50;        // +0x50 cleared by constructor / clear / Init [V]
    uint64_t     field_58;        // +0x58 cleared by constructor / clear / Init / reset [V]
};

// ---------------------------------------------------------------------------
// memory-area-ps4.cpp (TU 1507): a reserved virtual address range (4 GB
// stride, from s_nextVirtualMemoryAddress) that is backed on demand by direct or
// flexible memory in 2 MB-aligned pieces.  Class name UNRESOLVED (INFERRED from
// the file name: MemoryArea).  0x8018 bytes: the global instances g_1aaa058,
// g_1ab2070, ... are 0x8018 apart.
// ---------------------------------------------------------------------------
struct Unk_MemoryArea_8018
{
    uint32_t    m_addrSizeMB;     // +0x00 size of the range in MB            [V] [N 'm_addrSizeMB']
    uint32_t    field_04;         // +0x04 memory kind: 0 / 1 direct memory (1 = memory type 3), else flexible [V] [I]
    uint8_t*    m_startAddr;      // +0x08 start of the range                 [V] [N 'm_startAddr']
    const char* field_10;         // +0x10 name for sceKernelSetVirtualRangeName (may be NULL) [V]
    int64_t     field_18[0x1000]; // +0x18 physical page id per MB ('GetPhysicalPageId'); AllocateMemory /
                                  //       FreeMemory only write element 0 (direct-memory start / -1) [V]
};

void     sub_0c7b900(Unk_MemoryArea_8018* self);   // constructor (INFERRED): m_startAddr = 0
void     sub_0c7b910(Unk_MemoryArea_8018* self);   // same body (INFERRED: destructor)
void     sub_0c7b920(Unk_MemoryArea_8018* self, uint64_t addrSize, uint32_t kind, const char* name);  // 'Initialize'
void     sub_0c7ba40(Unk_MemoryArea_8018* self);   // FreeMemory over the whole range
uint8_t* sub_0c7ba60(const Unk_MemoryArea_8018* self);   // m_startAddr
void     FreeMemory(Unk_MemoryArea_8018* self, uint8_t* addr, uint32_t sizeMB);       // 0xc7ba70
void     sub_0c7bcc0(Unk_MemoryArea_8018* self);   // AllocateMemory over the whole range
void     AllocateMemory(Unk_MemoryArea_8018* self, uint8_t* addr, uint32_t sizeMB);   // 0xc7bcd0
uint32_t sub_0c7bfc0(const Unk_MemoryArea_8018* self);   // m_addrSizeMB
int64_t  GetPhysicalPageId(const Unk_MemoryArea_8018* self, uint32_t megaByteAddrIndex); // 0xc7bfd0
void     Remap(Unk_MemoryArea_8018* self);         // 0xc7c020: assert(false) only; arguments UNRESOLVED

extern uint8_t* g_153d928;   // s_nextVirtualMemoryAddress [N] (initial value in .data)

extern "C" {
int sceKernelAllocateDirectMemory(int64_t searchStart, int64_t searchEnd, size_t len, size_t alignment,
                                  int memoryType, int64_t* physAddrOut);   // libkernel (nid-hash name)
int sceKernelReleaseDirectMemory(int64_t start, size_t len);               // libkernel (nid-hash name)
int sceKernelMapFlexibleMemory(void** addrInOut, size_t len, int prot, int flags);   // libkernel (nid-hash name)
int sceKernelReleaseFlexibleMemory(void* addr, size_t len);                // libkernel (nid-hash name)
int sceKernelSetVirtualRangeName(void* addr, size_t len, const char* name);    // libkernel (nid-hash name)
}

// ---------------------------------------------------------------------------
// memory-util.cpp (TU 1502)
// ---------------------------------------------------------------------------
void  sub_0c76d00(void* pMem, uint64_t pattern, uint64_t size);       // 128-byte-block pattern fill
void* ScanAlignedMemoryForBadSignature(void* pMem, uint32_t inBlockSize, uint32_t signature);   // 0xc76d90
void  sub_0c76f30(Unk_MemoryArea_8018* area);                          // walk page ids (results unused)
bool  sub_0c76f80(const void* p);                                      // p in a memory area / linearizer range
void  sub_0c770d0(void);                                               // walk page ids of four areas
bool  sub_0c771e0(void* pMem, uint64_t count);                         // memory test, count = 16-byte units
// g_1aa4e50 (last bad block found by ScanAlignedMemoryForBadSignature) is file-static in
// memory-util.cpp: the original stores it rip-relative [V 0xc76f17].

// Object at +0x38 of the allocator base class (same object as
// Unk_AllocatorField38 in src/shared/corelib/memory/allocator-pool.h; this is a
// C view for code that reaches it through Unk_Allocator*).  Only slot +0x48,
// called with no argument besides `this`, is used here.  Type UNRESOLVED.
struct Unk_AllocatorDebugHook;
struct Unk_AllocatorDebugHook_vtbl {
    void* slot_00[9];                                   // +0x00 .. +0x40
    void (*slot_48)(Unk_AllocatorDebugHook* self);      // +0x48
};
struct Unk_AllocatorDebugHook {
    const Unk_AllocatorDebugHook_vtbl* vtbl;
};

// Allocator context id; when non-zero and the allocator registered under it
// embeds this heap at +0x50, every allocate / free / resize validates the heap.
extern uint32_t g_1aa4ed8;

struct Unk_AllocContext;
struct Unk_MemoryMapEntry;
const char* sub_0c80b50(const Unk_AllocContext* context);   // TU 1514: allocator context name (table g_14f48b0[id])
void        sub_0c85180(const char* fmt, ...);              // msg.cpp (TU 1523): vprintf wrapper
void        ValidateMemoryMapEntries(Unk_MemoryMapEntry* map);   // 0xc7a9a0, memory-map.cpp

uint32_t sub_0c6f800(void);   // TU 1490: 5-word generator step, returns the new word 0 (INFERRED: random number)
float    sub_0c6f700(void);   // TU 1490: random float (INFERRED [0,1)); nav-mesh-util.cpp (o55-nav-3)

// ---------------------------------------------------------------------------
// containers/tagged-heap.cpp (TU 1475), recon-d.  Original class name
// 'TaggedHeap' (strings 'Must provide a valid TaggedHeap',
// 'pTaggedHeap->GetBlockSize() * pTaggedHeap->GetBlockCount()'); the C view keeps
// the provisional tag Unk_TaggedHeap used by memory-linearizer.cpp.
// A fixed-size-block heap: block i lives at m_base + i * blockSize.  A block is
// owned by one of at most 32 registered tags; freeing a tag frees all its blocks.
// Bit sets are 64 qwords = 4096 bits (so at most 4096 blocks).  sizeof 0x4360.
// ---------------------------------------------------------------------------
enum { kTaggedHeapMaxTags = 32, kTaggedHeapBitWords = 64 };
static const uint64_t kTaggedHeapInvalidTag = ~(uint64_t)0;      // 'tag != kInvalidTag'

struct Unk_TaggedHeap
{
    Unk_SpinLock m_lock;                                   // +0x0000 lock (word +0, +0x10 zeroed)          [V]
    uint8_t*     field_20;                                 // +0x0020 memory base                         [V][I]
    int64_t      field_28;                                 // +0x0028 block size (GetBlockSize)           [V][N: GetBlockSize]
    int64_t      field_30;                                 // +0x0030 block count (GetBlockCount)         [V][N: m_blockCount]
    int64_t      m_lastAllocatedBlockIndex;                // +0x0038 reset to count-1                    [V][N]
    uint64_t     field_40[kTaggedHeapBitWords];            // +0x0040 blocks in use (any tag)             [V]
    uint64_t     field_240[kTaggedHeapMaxTags][kTaggedHeapBitWords]; // +0x0240 blocks per tag slot      [V]
    uint64_t     field_4240[kTaggedHeapMaxTags];           // +0x4240 tag value per slot, -1 = free       [V]
    uint64_t     field_4340;                               // +0x4340 slot-used bit mask (bits 0..31)     [V]
    int64_t      field_4348;                               // +0x4348 peak used bytes (updated on free)   [V][I]
    uint64_t     field_4350;                               // +0x4350 set to 0xffffffff, not read in TU 1475 [V]
    uint8_t      field_4358;                               // +0x4358 set to 1 by the ctor, not read here [V]
    uint8_t      field_4359;                               // +0x4359 search from m_lastAllocatedBlockIndex first [V][I]
    uint8_t      pad_435a[6];
};

void     sub_0c64dd0(Unk_TaggedHeap* heap);                // ctor
void     sub_0c66220(Unk_TaggedHeap* heap);                // reset (free every block)
void     sub_0c662c0(Unk_TaggedHeap* heap);                // identical copy of sub_0c66220
void     sub_0c66360(Unk_TaggedHeap* heap, int64_t blockSize, uint8_t* mem, uint64_t memSize,
                     uint32_t searchFromLast);             // init
bool     sub_0c67790(Unk_TaggedHeap* heap, uint64_t tag);  // register tag; false if already registered
uint64_t sub_0c67820(const Unk_TaggedHeap* heap, uint64_t tag);   // tag slot or -1
uint64_t AllocateTagIndex(Unk_TaggedHeap* heap, uint64_t tag);    // 0xc678a0
void     sub_0c679c0(Unk_TaggedHeap* heap, uint64_t tag);  // free the tag's blocks, unregister
void     sub_0c67a80(Unk_TaggedHeap* heap, uint64_t tag);  // free the tag's blocks
bool     sub_0c67e50(const Unk_TaggedHeap* heap, uint64_t tag);   // is tag registered
int64_t  sub_0c67ee0(const Unk_TaggedHeap* heap);          // free bytes
void*    sub_0c67f10(Unk_TaggedHeap* heap, int64_t size, uint32_t align, uint64_t tag);  // 'Allocate'
void     sub_0c68360(Unk_TaggedHeap* heap);                // empty (INFERRED: destructor)
bool     sub_0c68370(const Unk_TaggedHeap* heap, const void* p);   // p in an allocated block
bool     sub_0c683c0(const Unk_TaggedHeap* heap, const void* p, uint64_t tag);  // ... owned by tag
int64_t  sub_0c684b0(const Unk_TaggedHeap* heap, uint64_t tag);    // bytes owned by tag
void     sub_0c68560(void);                                // empty

#endif // UNK_MEMORY_H
