// memory-area-ps4.cpp
//
// TU 1507, 12 functions, 0x00c7b850 .. 0x00c7c059.
//
// File-name evidence: the __FILE__ string
//   'c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/memory/memory-area-ps4.cpp'
// (file argument of every assertion here).
//
// What it is: a reserved virtual address range (Unk_MemoryArea_8018, layout in
// unk/memory.h) that is backed by direct or flexible memory on request.
// Names from assert strings: AllocateVirtualMemoryAddressRange, Initialize,
// AllocateMemory, FreeMemory, GetPhysicalPageId, Remap, m_startAddr,
// m_addrSizeMB, s_nextVirtualMemoryAddress, addressAlignment, memorySize,
// addrSize, sizeMB, megaByteAddrIndex, vaddr, pageAddr, ret, retval, kAlign1M,
// SCE_KERNEL_APP_MAP_AREA_END_ADDR.
// The class name is not in the image; methods are free functions taking `self`.
#include <string.h>

#include "unk/corelib-memory.h"
#include "unk/memory.h"

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/memory/memory-area-ps4.cpp";

static const uint64_t kMB = 1024ULL * 1024ULL;
static const uint64_t kAddressAlignment = 0x100000000ULL;            // 4 GB per range
static const uint64_t kAppMapAreaEnd    = 0xFC00000000ULL;           // SCE_KERNEL_APP_MAP_AREA_END_ADDR (from the compare)

// Reserves the next 4 GB of virtual address space (no kernel call: the
// ranges are only handed out).  Inlined into Initialize; out-of-line copy at
// 0xc7b850.
static inline uint8_t* AllocateVirtualMemoryAddressRangeInline(uint64_t memorySize)
{
    if (!(memorySize <= kAddressAlignment))
        RECON_ASSERT_FAIL("memorySize <= addressAlignment", s_file, "AllocateVirtualMemoryAddressRange", "", 0x1c);
    uint8_t* const result = g_153d928;
    g_153d928 += kAddressAlignment;
    if (!((uint64_t)(uintptr_t)g_153d928 + kAddressAlignment < kAppMapAreaEnd))
        RECON_ASSERT_FAIL("(s_nextVirtualMemoryAddress + addressAlignment) < SCE_KERNEL_APP_MAP_AREA_END_ADDR",
                          s_file, "AllocateVirtualMemoryAddressRange", "", 0x20);
    return result;
}

// @func 0x00c7b850
// Name evidence: assert function string 'AllocateVirtualMemoryAddressRange'.
// The parameter is declared int64_t in unk/corelib-memory.h (recon-e); the
// compare is unsigned (jb), hence the cast.
uint8_t* sub_0c7b850(int64_t size)
{
    return AllocateVirtualMemoryAddressRangeInline((uint64_t)size);
}

// @func 0x00c7b900
// INFERRED: constructor.
void sub_0c7b900(Unk_MemoryArea_8018* self)
{
    self->m_startAddr = NULL;
}

// @func 0x00c7b910
// Same body as the constructor.  INFERRED: destructor.
void sub_0c7b910(Unk_MemoryArea_8018* self)
{
    self->m_startAddr = NULL;
}

// @func 0x00c7b920
// Name evidence: assert function string 'Initialize' (line 0x37).
void sub_0c7b920(Unk_MemoryArea_8018* self, uint64_t addrSize, uint32_t kind, const char* name)
{
    if (!((addrSize & (kMB - 1)) == 0))              // test r13d, 0xfffff
        RECON_ASSERT_FAIL("IsSizeAligned(addrSize, kAlign1M)", s_file, "Initialize", "", 0x37);
    self->m_addrSizeMB = (uint32_t)(addrSize >> 20);
    self->field_04     = kind;
    self->field_10     = name;
    self->m_startAddr  = AllocateVirtualMemoryAddressRangeInline(addrSize);
}

// @func 0x00c7ba40
// INFERRED role: release the whole range.
void sub_0c7ba40(Unk_MemoryArea_8018* self)
{
    if (self->m_startAddr != NULL && self->m_addrSizeMB != 0)
        FreeMemory(self, self->m_startAddr, self->m_addrSizeMB);
}

// @func 0x00c7ba60
uint8_t* sub_0c7ba60(const Unk_MemoryArea_8018* self)
{
    return self->m_startAddr;
}

// Range checks shared by AllocateMemory / FreeMemory (inlined in both).
#define AREA_CHECK_RANGE(funcName, l0, l1, l2, l3)                                                      \
    do {                                                                                                \
        if (!(addr >= self->m_startAddr))                                                               \
            RECON_ASSERT_FAIL("addr >= m_startAddr", s_file, funcName, "", l0);                         \
        if (!((uint64_t)(uintptr_t)addr + (uint64_t)sizeMB * kMB                                        \
              <= (uint64_t)(uintptr_t)self->m_startAddr + (uint64_t)self->m_addrSizeMB * kMB))         \
            RECON_ASSERT_FAIL("(addr + sizeMB * (1024ULL * 1024ULL)) <= (m_startAddr + m_addrSizeMB * (1024ULL * 1024ULL))", \
                              s_file, funcName, "", l1);                                                \
        if (!(((uintptr_t)addr & (2 * kMB - 1)) == 0))                                                  \
            RECON_ASSERT_FAIL("IsSizeAligned(addr, (2ULL * 1024ULL * 1024ULL))", s_file, funcName, "", l2); \
        if (!((sizeMB & 1) == 0))                                                                       \
            RECON_ASSERT_FAIL("IsSizeAligned(sizeMB, (2ULL * 1024ULL * 1024ULL) / (1024ULL * 1024ULL))", \
                              s_file, funcName, "", l3);                                                \
    } while (0)

// @func 0x00c7ba70
// Name evidence: assert function string 'FreeMemory' (lines 0x93..0xad).
// Direct memory (kind 0 / 1): unmap, then release the direct memory recorded
// in field_18[0] and set it to -1.  Flexible: release, then unmap.
void FreeMemory(Unk_MemoryArea_8018* self, uint8_t* addr, uint32_t sizeMB)
{
    AREA_CHECK_RANGE("FreeMemory", 0x93, 0x95, 0x96, 0x97);

    const uint64_t size = (uint64_t)sizeMB << 20;
    if ((self->field_04 | 1) == 1) {
        int ret = sceKernelMunmap(addr, size);
        if (!(ret == 0))
            RECON_ASSERT_FAIL("ret == 0", s_file, "FreeMemory", "", 0xa0);
        ret = sceKernelReleaseDirectMemory(self->field_18[0], size);
        if (!(ret == 0))
            RECON_ASSERT_FAIL("ret == 0", s_file, "FreeMemory", "", 0xa3);
        self->field_18[0] = -1;
    } else {
        int ret = sceKernelReleaseFlexibleMemory(addr, size);
        if (!(ret == 0))
            RECON_ASSERT_FAIL("ret == 0", s_file, "FreeMemory", "", 0xaa);
        ret = sceKernelMunmap(addr, size);
        if (!(ret == 0))
            RECON_ASSERT_FAIL("ret == 0", s_file, "FreeMemory", "", 0xad);
    }
}

// @func 0x00c7bcc0
// INFERRED role: back the whole range.
void sub_0c7bcc0(Unk_MemoryArea_8018* self)
{
    AllocateMemory(self, self->m_startAddr, self->m_addrSizeMB);
}

// @func 0x00c7bcd0
// Name evidence: assert function string 'AllocateMemory' (lines 0x56..0x8a).
// Direct memory (kind 0 / 1): allocate sizeMB MB of direct memory (memory type
// 0 for kind 0, 3 for kind 1, 2 MB alignment) and map it at addr (protection
// 0x33, no flags); flexible: map flexible memory with flags 0x90.  The direct
// memory start (0 for flexible) is stored in field_18[0].  The range is then
// named after field_10 (31 characters at most).
// SDK constant names for 0x33 / 0x90 / memory type 3 are UNRESOLVED.
void AllocateMemory(Unk_MemoryArea_8018* self, uint8_t* addr, uint32_t sizeMB)
{
    AREA_CHECK_RANGE("AllocateMemory", 0x56, 0x58, 0x59, 0x5a);

    const uint64_t size = (uint64_t)sizeMB << 20;
    const uint32_t kind = self->field_04;
    int64_t dmStart = 0;
    if ((kind | 1) == 1) {
        const int memoryType = ((kind | 2) != 2) ? 3 : 0;
        int ret = sceKernelAllocateDirectMemory(0, (int64_t)sceKernelGetDirectMemorySize(), size, 0x200000,
                                                memoryType, &dmStart);
        if (!(ret == 0))
            RECON_ASSERT_FAIL("ret == 0", s_file, "AllocateMemory", "", 0x66);
    }

    self->field_18[0] = dmStart;
    void* vaddr = addr;
    if ((kind | 1) == 1) {
        int ret = sceKernelMapDirectMemory(&vaddr, size, 0x33, 0, dmStart, 0x200000);
        if (!(ret == 0))
            RECON_ASSERT_FAIL("ret == 0", s_file, "AllocateMemory", "", 0x76);
    } else {
        int ret = sceKernelMapFlexibleMemory(&vaddr, size, 0x33, 0x90);
        if (!(ret == 0))
            RECON_ASSERT_FAIL("ret == 0", s_file, "AllocateMemory", "", 0x7c);
    }
    if (!(vaddr == (void*)addr))
        RECON_ASSERT_FAIL("vaddr == (void*)pageAddr", s_file, "AllocateMemory", "", 0x81);

    if (self->field_10 != NULL) {
        char name[0x20];
        strncpy(name, self->field_10, 0x1f);
        name[0x1f] = 0;
        int retval = sceKernelSetVirtualRangeName(vaddr, size, name);
        if (!(retval == 0))
            RECON_ASSERT_FAIL("retval == 0", s_file, "AllocateMemory", "", 0x8a);
    }
}

// @func 0x00c7bfc0
uint32_t sub_0c7bfc0(const Unk_MemoryArea_8018* self)
{
    return self->m_addrSizeMB;
}

// @func 0x00c7bfd0
// Name evidence: assert function string 'GetPhysicalPageId' (line 0xc3).
// Note the check allows index == m_addrSizeMB.
int64_t GetPhysicalPageId(const Unk_MemoryArea_8018* self, uint32_t megaByteAddrIndex)
{
    if (!(megaByteAddrIndex <= self->m_addrSizeMB))
        RECON_ASSERT_FAIL("megaByteAddrIndex <= m_addrSizeMB", s_file, "GetPhysicalPageId", "", 0xc3);
    return self->field_18[megaByteAddrIndex];
}

// @func 0x00c7c020
// Name evidence: assert function string 'Remap' (line 0xca).  Unimplemented on
// this platform: asserts and returns.  No register argument is read, so the
// parameter list is UNRESOLVED.
void Remap(Unk_MemoryArea_8018* self)
{
    (void)self;
    RECON_ASSERT_FAIL("false", s_file, "Remap", "", 0xca);
}
