// Reconstruction of TU 1513 (0xc80520..0xc80b4d, 7 functions).
// Original path (string in the image, used as __FILE__ by the asserts below):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/memory/memory-linearizer.cpp
//
// What it is: an object (one instance, g_1ae2100, built by memory.cpp's static
// initialiser) that takes up to kMaxNumBlocks (0x400) blocks of direct memory
// from a tagged heap and maps them back to back into one reserved linear
// address range, so that scattered blocks can be addressed contiguously.
// Activate: allocate the blocks, find each block's direct-memory offset with
// sceKernelVirtualQuery, unmap it and map the same direct memory at
// base + i * blockSize.  Deactivate undoes this and frees the blocks.
//
// Names: 'Init' (0xc80560), 'Activate', 'Deactivate' are function-name strings
// of their asserts; m_memorySize, m_blockSize, m_alignment, kMaxNumBlocks,
// kAlign1M, IsSizeAligned, pTaggedHeap, pBlock, queryInfo, offsetToDmStart,
// expectedAddr, vaddr, ret come from assert texts.  The class name is
// INFERRED from the file name (Unk_MemoryLinearizer).

#include "unk/corelib-memory.h"

static const char kThisFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/memory/memory-linearizer.cpp";

// INFERRED inline helper named by the assert texts; the alignment is a 32-bit
// value ('mov eax, r15d ; dec rax').
static inline bool IsSizeAligned(int64_t size, uint32_t alignment)
{
    return (size & ((uint64_t)alignment - 1)) == 0;
}
static const uint32_t kAlign1M = 0x100000;
static const uint64_t kMaxNumBlocks = 0x400;   // unsigned: the assert compares with jb (0xc808e2)

// @func 0x00c80520
// Constructor: clears every member up to and including the active flag.
void sub_0c80520(Unk_MemoryLinearizer *self)
{
    self->field_00 = NULL;
    self->field_08 = 0;
    self->field_10 = NULL;
    self->m_memorySize = 0;
    self->m_blockSize = 0;
    self->field_30 = 0;
}

// @func 0x00c80540
// Destructor (registered with __cxa_atexit): releases the heap tag.
void sub_0c80540(Unk_MemoryLinearizer *self)
{
    if (self->field_00)
        sub_0c679c0(self->field_00, self->field_08);
}

// @func 0x00c80560
// Name evidence: assert function-name string 'Init'.  Registers the tag with
// the heap (sub_0c67790), reserves requiredMemorySize bytes of address space
// (sub_0c7b850, memory-area-ps4.cpp) and records the geometry.
void sub_0c80560(Unk_MemoryLinearizer *self, Unk_TaggedHeap *pTaggedHeap,
                 int64_t requiredMemorySize, int64_t requiredBlockSize, uint64_t alignment,
                 uint64_t tag)
{
    RECON_ASSERT(pTaggedHeap, "pTaggedHeap", kThisFile, "Init", 0x2e);
    RECON_ASSERT(IsSizeAligned(alignment, kAlign1M), "IsSizeAligned(alignment, kAlign1M)",
                 kThisFile, "Init", 0x2f);
    RECON_ASSERT(requiredBlockSize > 0 && IsSizeAligned(requiredBlockSize, kAlign1M),
                 "requiredBlockSize > 0 && IsSizeAligned(requiredBlockSize, kAlign1M)",
                 kThisFile, "Init", 0x30);
    RECON_ASSERT(IsSizeAligned(requiredMemorySize, (uint32_t)requiredBlockSize),
                 "IsSizeAligned(requiredMemorySize, requiredBlockSize)", kThisFile, "Init", 0x31);

    self->field_00 = pTaggedHeap;
    self->field_08 = tag;
    sub_0c67790(pTaggedHeap, tag);
    self->field_10 = sub_0c7b850(requiredMemorySize);
    self->m_memorySize = requiredMemorySize;
    self->m_blockSize = requiredBlockSize;
    self->m_alignment = alignment;
}

// @func 0x00c806c0
// Name evidence: assert function-name string 'Activate'.
void Activate(Unk_MemoryLinearizer *self)
{
    RECON_ASSERT(IsSizeAligned(self->m_alignment, kAlign1M), "IsSizeAligned(m_alignment, kAlign1M)",
                 kThisFile, "Activate", 0x40);
    RECON_ASSERT(self->m_blockSize > 0 && IsSizeAligned(self->m_blockSize, kAlign1M),
                 "m_blockSize > 0 && IsSizeAligned(m_blockSize, kAlign1M)", kThisFile, "Activate", 0x41);
    RECON_ASSERT(IsSizeAligned(self->m_memorySize, (uint32_t)self->m_blockSize),
                 "IsSizeAligned(m_memorySize, m_blockSize)", kThisFile, "Activate", 0x42);

    int64_t numBlocks = self->m_memorySize / self->m_blockSize;
    for (int64_t i = 0; i < numBlocks; ++i) {
        void *pBlock = sub_0c67f10(self->field_00, self->m_blockSize, (uint32_t)self->m_alignment,
                                   self->field_08);
        RECON_ASSERT(pBlock, "pBlock", kThisFile, "Activate", 0x48);

        SceKernelVirtualQueryInfo queryInfo;
        int ret = sceKernelVirtualQuery(pBlock, 0, &queryInfo, sizeof(queryInfo));
        RECON_ASSERT(ret == 0, "ret == 0", kThisFile, "Activate", 0x4f);
        RECON_ASSERT(queryInfo.isDirectMemory, "queryInfo.isDirectMemory", kThisFile, "Activate", 0x51);

        int64_t offsetToDmStart = ((uint8_t *)pBlock - (uint8_t *)queryInfo.start) + queryInfo.offset;
        RECON_ASSERT(!(offsetToDmStart & (self->m_alignment - 1)),
                     "!(offsetToDmStart & (m_alignment - 1))", kThisFile, "Activate", 0x53);
        RECON_ASSERT(i < kMaxNumBlocks, "i < kMaxNumBlocks", kThisFile, "Activate", 0x56);

        self->field_38[i] = pBlock;
        self->field_2038[i] = offsetToDmStart;

        ret = sceKernelMunmap(pBlock, self->m_blockSize);
        RECON_ASSERT(ret == 0, "ret == 0", kThisFile, "Activate", 0x5c);

        void *expectedAddr = self->field_10 + self->m_blockSize * i;
        void *vaddr = expectedAddr;
        // prot 0x33: CPU read/write + GPU read/write; flags 0x90: fixed, no overwrite
        // (SDK constant names INFERRED).
        ret = sceKernelMapDirectMemory(&vaddr, self->m_blockSize, 0x33, 0x90, offsetToDmStart,
                                       self->m_alignment);
        RECON_ASSERT(expectedAddr == vaddr, "expectedAddr == vaddr", kThisFile, "Activate", 0x67);
        RECON_ASSERT(ret == 0, "ret == 0", kThisFile, "Activate", 0x68);
    }
    self->field_30 = 1;
}

// @func 0x00c80a30
// Name evidence: assert function-name string 'Deactivate'.  Unmaps the linear
// range, maps every block's direct memory back at its original address
// (results not checked), then releases the tag's blocks (sub_0c67a80).
void Deactivate(Unk_MemoryLinearizer *self)
{
    if (self->field_30) {
        int ret = sceKernelMunmap(self->field_10, self->m_memorySize);
        RECON_ASSERT(ret == 0, "ret == 0", kThisFile, "Deactivate", 0x76);

        int64_t numBlocks = self->m_memorySize / self->m_blockSize;
        for (int64_t i = 0; i < numBlocks; ++i) {
            void *addr = self->field_38[i];
            sceKernelMapDirectMemory(&addr, self->m_blockSize, 0x33, 0x90, self->field_2038[i],
                                     self->m_alignment);
        }
        sub_0c67a80(self->field_00, self->field_08);
    }
    self->field_30 = 0;
}

// @func 0x00c80b30
// Base of the linear range while active, else NULL.
uint8_t *sub_0c80b30(const Unk_MemoryLinearizer *self)
{
    return self->field_30 ? self->field_10 : NULL;
}

// @func 0x00c80b40
// Size of the linear range while active, else 0.
int64_t sub_0c80b40(const Unk_MemoryLinearizer *self)
{
    return self->field_30 ? self->m_memorySize : 0;
}
